#include <errno.h>
#include <pipewire/pipewire.h>
#include <pthread.h>
#include <spa/buffer/meta.h>
#include <spa/param/param.h>
#include <spa/param/video/format-utils.h>
#include <spa/pod/builder.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

// PipeWire MemFd-only ScreenCast capture ring.
// Zero policy in C: only validates chunk/stride/crop bounds and copies newest frame
// into an owned bounce buffer for Blood to copy out.

#define BS_PW_MAX_DIM 16384U
#define BS_PW_FMT_BGRA 1U
#define BS_PW_FMT_RGBA 2U

typedef struct {
    struct pw_thread_loop *loop;
    struct pw_context *context;
    struct pw_core *core;
    struct pw_stream *stream;
    struct spa_hook stream_listener;
    int32_t is_window;

    struct spa_video_info_raw video_info;
    int32_t has_format;

    pthread_mutex_t mu;
    uint8_t *buf;
    size_t buf_cap;
    size_t buf_len;
    uint32_t width;
    uint32_t height;
    uint32_t fmt;
    int32_t has_crop;
    int32_t crop_x;
    int32_t crop_y;
    uint32_t crop_w;
    uint32_t crop_h;
    uint64_t seq;
    uint64_t dropped_no_crop;
    int32_t broken;
} PwCapture;

int32_t bs_pw_ping(void) {
    return pw_get_library_version() != NULL ? 1 : 0;
}

static void on_state_changed(void *userdata,
                             enum pw_stream_state old_state,
                             enum pw_stream_state state,
                             const char *error) {
    (void)old_state;
    (void)error;
    PwCapture *cap = (PwCapture *)userdata;
    if (state == PW_STREAM_STATE_ERROR ||
        (state == PW_STREAM_STATE_UNCONNECTED && old_state != PW_STREAM_STATE_UNCONNECTED)) {
        pthread_mutex_lock(&cap->mu);
        cap->broken = 1;
        pthread_mutex_unlock(&cap->mu);
    }
}

static void on_param_changed(void *userdata, uint32_t id, const struct spa_pod *param) {
    PwCapture *cap = (PwCapture *)userdata;
    if (param == NULL || id != SPA_PARAM_Format) {
        return;
    }
    struct spa_video_info_raw info;
    memset(&info, 0, sizeof(info));
    if (spa_format_video_raw_parse(param, &info) < 0) {
        return;
    }
    cap->video_info = info;
    cap->has_format = 1;
    if (cap->is_window) {
        uint8_t buffer[256];
        struct spa_pod_builder b = SPA_POD_BUILDER_INIT(buffer, sizeof(buffer));
        const struct spa_pod *meta = spa_pod_builder_add_object(&b,
            SPA_TYPE_OBJECT_ParamMeta, SPA_PARAM_Meta,
            SPA_PARAM_META_type, SPA_POD_Id(SPA_META_VideoCrop),
            SPA_PARAM_META_size, SPA_POD_Int((int32_t)sizeof(struct spa_meta_region)));
        pw_stream_update_params(cap->stream, &meta, 1);
    }
}

static void on_process(void *userdata) {
    PwCapture *cap = (PwCapture *)userdata;
    struct pw_buffer *newest = NULL;
    struct pw_buffer *b = NULL;
    // Dequeue all, keep only newest (oracle capture.rs:541-544).
    while ((b = pw_stream_dequeue_buffer(cap->stream)) != NULL) {
        if (newest != NULL) {
            pw_stream_queue_buffer(cap->stream, newest);
        }
        newest = b;
    }
    if (newest == NULL) {
        return;
    }

    struct spa_buffer *sb = newest->buffer;
    if (!cap->has_format || sb == NULL || sb->n_datas == 0) {
        pw_stream_queue_buffer(cap->stream, newest);
        return;
    }

    uint32_t fmt = 0;
    if (cap->video_info.format == SPA_VIDEO_FORMAT_BGRx ||
        cap->video_info.format == SPA_VIDEO_FORMAT_BGRA) {
        fmt = BS_PW_FMT_BGRA;
    } else if (cap->video_info.format == SPA_VIDEO_FORMAT_RGBx ||
               cap->video_info.format == SPA_VIDEO_FORMAT_RGBA) {
        fmt = BS_PW_FMT_RGBA;
    } else {
        pw_stream_queue_buffer(cap->stream, newest);
        return;
    }

    uint32_t w = cap->video_info.size.width;
    uint32_t h = cap->video_info.size.height;
    if (w == 0 || h == 0 || w > BS_PW_MAX_DIM || h > BS_PW_MAX_DIM) {
        pw_stream_queue_buffer(cap->stream, newest);
        return;
    }

    int32_t has_crop = 0;
    int32_t cx = 0, cy = 0;
    uint32_t cw = 0, ch = 0;
    struct spa_meta_region *crop = (struct spa_meta_region *)spa_buffer_find_meta_data(
        sb, SPA_META_VideoCrop, sizeof(struct spa_meta_region));
    if (crop != NULL && spa_meta_region_is_valid(crop)) {
        cx = crop->region.position.x;
        cy = crop->region.position.y;
        cw = crop->region.size.width;
        ch = crop->region.size.height;
        // Negative origins and empty/out-of-frame crops are hostile. Extents
        // may only be clamped to the remaining frame, never wrapped.
        if (cx < 0 || cy < 0 || cw == 0 || ch == 0 ||
            (uint32_t)cx >= w || (uint32_t)cy >= h) {
            pw_stream_queue_buffer(cap->stream, newest);
            return;
        }
        uint32_t max_w = w - (uint32_t)cx;
        uint32_t max_h = h - (uint32_t)cy;
        if (cw > max_w) cw = max_w;
        if (ch > max_h) ch = max_h;
        if (cw == 0 || ch == 0) {
            pw_stream_queue_buffer(cap->stream, newest);
            return;
        }
        has_crop = 1;
    } else if (cap->is_window != 0) {
        pthread_mutex_lock(&cap->mu);
        cap->dropped_no_crop += 1;
        pthread_mutex_unlock(&cap->mu);
        pw_stream_queue_buffer(cap->stream, newest);
        return;
    }

    struct spa_data *d = &sb->datas[0];
    if (d->data == NULL || d->chunk == NULL) {
        pw_stream_queue_buffer(cap->stream, newest);
        return;
    }
    if ((d->chunk->flags & SPA_CHUNK_FLAG_CORRUPTED) != 0 || d->chunk->size == 0) {
        pw_stream_queue_buffer(cap->stream, newest);
        return;
    }

    uint64_t row_bytes = (uint64_t)w * 4ULL;
    if (d->chunk->stride < 0 || (uint64_t)d->chunk->stride < row_bytes) {
        pw_stream_queue_buffer(cap->stream, newest);
        return;
    }
    uint64_t stride = (uint64_t)d->chunk->stride;
    uint64_t offset = (uint64_t)d->chunk->offset;
    uint64_t needed_src = stride * (uint64_t)h;
    if (needed_src > (uint64_t)d->chunk->size ||
        offset > (uint64_t)d->maxsize ||
        (uint64_t)d->chunk->size > (uint64_t)d->maxsize - offset) {
        pw_stream_queue_buffer(cap->stream, newest);
        return;
    }

    uint64_t dst_bytes = row_bytes * (uint64_t)h;
    const uint8_t *src_base = (const uint8_t *)d->data + offset;

    pthread_mutex_lock(&cap->mu);
    if (dst_bytes > cap->buf_cap) {
        uint8_t *grown = (uint8_t *)realloc(cap->buf, (size_t)dst_bytes);
        if (grown == NULL) {
            pthread_mutex_unlock(&cap->mu);
            pw_stream_queue_buffer(cap->stream, newest);
            return;
        }
        cap->buf = grown;
        cap->buf_cap = (size_t)dst_bytes;
    }
    for (uint32_t y = 0; y < h; y++) {
        memcpy(cap->buf + (size_t)y * (size_t)row_bytes,
               src_base + (size_t)y * (size_t)stride,
               (size_t)row_bytes);
    }
    if (cap->video_info.format == SPA_VIDEO_FORMAT_BGRx ||
        cap->video_info.format == SPA_VIDEO_FORMAT_RGBx) {
        for (size_t i = 3; i < dst_bytes; i += 4) cap->buf[i] = 255;
    }
    cap->buf_len = (size_t)dst_bytes;
    cap->width = w;
    cap->height = h;
    cap->fmt = fmt;
    cap->has_crop = has_crop;
    cap->crop_x = cx;
    cap->crop_y = cy;
    cap->crop_w = cw;
    cap->crop_h = ch;
    cap->seq += 1;
    pthread_mutex_unlock(&cap->mu);

    pw_stream_queue_buffer(cap->stream, newest);
}

static const struct pw_stream_events k_stream_events = {
    PW_VERSION_STREAM_EVENTS,
    .state_changed = on_state_changed,
    .param_changed = on_param_changed,
    .process = on_process,
};

static pthread_once_t k_pw_init_once = PTHREAD_ONCE_INIT;

static void do_pw_init(void) {
    pw_init(NULL, NULL);
}

uint64_t bs_pw_connect(int32_t pw_fd, uint32_t node_id, int32_t is_window) {
    if (pw_fd < 0) {
        return 0;
    }
    pthread_once(&k_pw_init_once, do_pw_init);

    PwCapture *cap = (PwCapture *)calloc(1, sizeof(PwCapture));
    if (cap == NULL) {
        close(pw_fd);
        return 0;
    }
    cap->is_window = is_window;
    pthread_mutex_init(&cap->mu, NULL);

    cap->loop = pw_thread_loop_new("bloody-stoop-pw", NULL);
    if (cap->loop == NULL) {
        close(pw_fd);
        pthread_mutex_destroy(&cap->mu);
        free(cap);
        return 0;
    }

    cap->context = pw_context_new(pw_thread_loop_get_loop(cap->loop), NULL, 0);
    if (cap->context == NULL) {
        close(pw_fd);
        pw_thread_loop_destroy(cap->loop);
        pthread_mutex_destroy(&cap->mu);
        free(cap);
        return 0;
    }

    // PipeWire takes ownership even on error (see pipewire/core.h).
    cap->core = pw_context_connect_fd(cap->context, pw_fd, NULL, 0);
    if (cap->core == NULL) {
        pw_context_destroy(cap->context);
        pw_thread_loop_destroy(cap->loop);
        pthread_mutex_destroy(&cap->mu);
        free(cap);
        return 0;
    }

    struct pw_properties *props = pw_properties_new(
        PW_KEY_MEDIA_TYPE, "Video",
        PW_KEY_MEDIA_CATEGORY, "Capture",
        PW_KEY_MEDIA_ROLE, "Screen",
        PW_KEY_NODE_DONT_RECONNECT, "true",
        "node.dont-fallback", "true",
        NULL);

    cap->stream = pw_stream_new(cap->core, "bloody-stoop-capture", props);
    if (cap->stream == NULL) {
        pw_core_disconnect(cap->core);
        pw_context_destroy(cap->context);
        pw_thread_loop_destroy(cap->loop);
        pthread_mutex_destroy(&cap->mu);
        free(cap);
        return 0;
    }

    pw_stream_add_listener(cap->stream, &cap->stream_listener, &k_stream_events, cap);

    uint8_t pod_buf[1024];
    struct spa_pod_builder b = SPA_POD_BUILDER_INIT(pod_buf, sizeof(pod_buf));
    const struct spa_pod *params[2];
    uint32_t n_params = 0;

    // MemFd-only raw video formats (NO DMA-BUF modifiers!).
    struct spa_rectangle def_size = SPA_RECTANGLE(1920, 1080);
    struct spa_rectangle min_size = SPA_RECTANGLE(1, 1);
    struct spa_rectangle max_size = SPA_RECTANGLE(BS_PW_MAX_DIM, BS_PW_MAX_DIM);
    struct spa_fraction def_fps = SPA_FRACTION(30, 1);
    struct spa_fraction min_fps = SPA_FRACTION(0, 1);
    struct spa_fraction max_fps = SPA_FRACTION(30, 1);

    params[n_params++] = (const struct spa_pod *)spa_pod_builder_add_object(
        &b,
        SPA_TYPE_OBJECT_Format, SPA_PARAM_EnumFormat,
        SPA_FORMAT_mediaType, SPA_POD_Id(SPA_MEDIA_TYPE_video),
        SPA_FORMAT_mediaSubtype, SPA_POD_Id(SPA_MEDIA_SUBTYPE_raw),
        SPA_FORMAT_VIDEO_format, SPA_POD_CHOICE_ENUM_Id(
            5,
            SPA_VIDEO_FORMAT_BGRx,
            SPA_VIDEO_FORMAT_BGRx,
            SPA_VIDEO_FORMAT_BGRA,
            SPA_VIDEO_FORMAT_RGBx,
            SPA_VIDEO_FORMAT_RGBA),
        SPA_FORMAT_VIDEO_size, SPA_POD_CHOICE_RANGE_Rectangle(&def_size, &min_size, &max_size),
        SPA_FORMAT_VIDEO_framerate, SPA_POD_CHOICE_RANGE_Fraction(&def_fps, &min_fps, &max_fps),
        SPA_FORMAT_VIDEO_maxFramerate, SPA_POD_CHOICE_RANGE_Fraction(&def_fps, &min_fps, &max_fps));

    if (is_window != 0) {
        params[n_params++] = (const struct spa_pod *)spa_pod_builder_add_object(
            &b,
            SPA_TYPE_OBJECT_ParamMeta, SPA_PARAM_Meta,
            SPA_PARAM_META_type, SPA_POD_Id(SPA_META_VideoCrop),
            SPA_PARAM_META_size, SPA_POD_Int((int32_t)sizeof(struct spa_meta_region)));
    }

    int rc = pw_stream_connect(
        cap->stream,
        PW_DIRECTION_INPUT,
        node_id,
        (enum pw_stream_flags)(PW_STREAM_FLAG_AUTOCONNECT |
                               PW_STREAM_FLAG_MAP_BUFFERS |
                               PW_STREAM_FLAG_DONT_RECONNECT),
        params,
        n_params);
    if (rc < 0 || pw_thread_loop_start(cap->loop) < 0) {
        pw_stream_destroy(cap->stream);
        pw_core_disconnect(cap->core);
        pw_context_destroy(cap->context);
        pw_thread_loop_destroy(cap->loop);
        pthread_mutex_destroy(&cap->mu);
        free(cap);
        return 0;
    }

    return (uint64_t)(uintptr_t)cap;
}

int32_t bs_pw_broken(uint64_t handle) {
    if (!handle) return 1;
    PwCapture *cap = (PwCapture *)(uintptr_t)handle;
    pthread_mutex_lock(&cap->mu);
    int32_t broken = cap->broken;
    pthread_mutex_unlock(&cap->mu);
    return broken;
}

void bs_pw_disconnect(uint64_t handle) {
    if (handle == 0) {
        return;
    }
    PwCapture *cap = (PwCapture *)(uintptr_t)handle;
    pw_thread_loop_stop(cap->loop);
    pw_stream_destroy(cap->stream);
    pw_core_disconnect(cap->core);
    pw_context_destroy(cap->context);
    pw_thread_loop_destroy(cap->loop);
    pthread_mutex_destroy(&cap->mu);
    free(cap->buf);
    free(cap);
}

int32_t bs_pw_status(uint64_t handle,
                     uint64_t *seq_out,
                     uint32_t *w_out,
                     uint32_t *h_out,
                     uint32_t *fmt_out,
                     int32_t *has_crop_out,
                     int32_t *crop_x,
                     int32_t *crop_y,
                     uint32_t *crop_w,
                     uint32_t *crop_h,
                     uint64_t *dropped_no_crop_out,
                     int32_t *broken_out) {
    if (handle == 0) {
        return -EINVAL;
    }
    PwCapture *cap = (PwCapture *)(uintptr_t)handle;
    pthread_mutex_lock(&cap->mu);
    if (seq_out != NULL) *seq_out = cap->seq;
    if (w_out != NULL) *w_out = cap->width;
    if (h_out != NULL) *h_out = cap->height;
    if (fmt_out != NULL) *fmt_out = cap->fmt;
    if (has_crop_out != NULL) *has_crop_out = cap->has_crop;
    if (crop_x != NULL) *crop_x = cap->crop_x;
    if (crop_y != NULL) *crop_y = cap->crop_y;
    if (crop_w != NULL) *crop_w = cap->crop_w;
    if (crop_h != NULL) *crop_h = cap->crop_h;
    if (dropped_no_crop_out != NULL) *dropped_no_crop_out = cap->dropped_no_crop;
    if (broken_out != NULL) *broken_out = cap->broken;
    pthread_mutex_unlock(&cap->mu);
    return 0;
}

int32_t bs_pw_copy_latest(uint64_t handle,
                          uint8_t *dst,
                          size_t dst_cap,
                          uint64_t *seq_out,
                          uint32_t *w_out,
                          uint32_t *h_out,
                          uint32_t *fmt_out,
                          int32_t *has_crop_out,
                          int32_t *crop_x,
                          int32_t *crop_y,
                          uint32_t *crop_w,
                          uint32_t *crop_h) {
    if (handle == 0 || dst == NULL) {
        return -EINVAL;
    }
    PwCapture *cap = (PwCapture *)(uintptr_t)handle;
    pthread_mutex_lock(&cap->mu);
    if (cap->seq == 0 || cap->buf == NULL || cap->buf_len == 0) {
        pthread_mutex_unlock(&cap->mu);
        return -EAGAIN;
    }
    if (cap->buf_len > dst_cap) {
        pthread_mutex_unlock(&cap->mu);
        return -ENOSPC;
    }
    memcpy(dst, cap->buf, cap->buf_len);
    if (seq_out != NULL) *seq_out = cap->seq;
    if (w_out != NULL) *w_out = cap->width;
    if (h_out != NULL) *h_out = cap->height;
    if (fmt_out != NULL) *fmt_out = cap->fmt;
    if (has_crop_out != NULL) *has_crop_out = cap->has_crop;
    if (crop_x != NULL) *crop_x = cap->crop_x;
    if (crop_y != NULL) *crop_y = cap->crop_y;
    if (crop_w != NULL) *crop_w = cap->crop_w;
    if (crop_h != NULL) *crop_h = cap->crop_h;
    pthread_mutex_unlock(&cap->mu);
    return 0;
}
