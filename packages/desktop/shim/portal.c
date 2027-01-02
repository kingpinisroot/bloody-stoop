#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <gio/gio.h>
#include <gio/gunixfdlist.h>
#include <poll.h>
#include <signal.h>
#include <spawn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define BS_MAX_SCM_FDS 32
#define PORTAL_BUS "org.freedesktop.portal.Desktop"
#define PORTAL_PATH "/org/freedesktop/portal/desktop"
#define REGISTRY_IFACE "org.freedesktop.host.portal.Registry"
#define SESSION_IFACE "org.freedesktop.portal.Session"
#define REQUEST_IFACE "org.freedesktop.portal.Request"
#define SCREENCAST_IFACE "org.freedesktop.portal.ScreenCast"
#define REMOTEDESKTOP_IFACE "org.freedesktop.portal.RemoteDesktop"
#define CLIPBOARD_IFACE "org.freedesktop.portal.Clipboard"
#define SHORTCUTS_IFACE "org.freedesktop.portal.GlobalShortcuts"
#define MUTTER_BUS "org.gnome.Mutter.DisplayConfig"
#define MUTTER_PATH "/org/gnome/Mutter/DisplayConfig"
#define NOTIFY_BUS "org.freedesktop.Notifications"
#define NOTIFY_PATH "/org/freedesktop/Notifications"
#define PORTAL_START_INVALID_RESULT 2

// ---------------------------------------------------------------------------
// Low-level POSIX FD / SCM_RIGHTS / monotonic clock helpers
// ---------------------------------------------------------------------------

uint64_t bs_clock_monotonic_us(void) {
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        return 0;
    }
    if (ts.tv_sec < 0 || ts.tv_nsec < 0) {
        return 0;
    }
    return (uint64_t)ts.tv_sec * 1000000ULL + (uint64_t)ts.tv_nsec / 1000ULL;
}

// The callback runs synchronously on the daemon thread. No Blood borrows
// survive a call into GLib, and the PipeWire threads never see the handle.
extern int32_t bs_poll_turn(uint64_t);
static _Thread_local uint64_t turn_handle;
static _Thread_local uint64_t clip_deadline_ms;

void bs_turn_bind(uint64_t handle) { turn_handle = handle; }
int32_t bs_turn_interrupted(void) {
    return turn_handle ? bs_poll_turn(turn_handle) : 0;
}
uint64_t bs_wall_ms(void) { return (uint64_t)(g_get_real_time() / 1000); }
void bs_clip_deadline(uint64_t deadline) { clip_deadline_ms = deadline; }
static int clip_timeout(void) {
    uint64_t now = bs_clock_monotonic_us() / 1000;
    if (!clip_deadline_ms) return 2000;
    if (now >= clip_deadline_ms) return 1;
    return (int)MIN(clip_deadline_ms - now, 2000);
}

int32_t bs_read_keymap(int32_t fd, uint8_t *dst, size_t size) {
    struct stat st;
    if (!size || !dst || fstat(fd, &st) || !S_ISREG(st.st_mode) ||
        st.st_size < (off_t)size) return -EINVAL;
    for (size_t pos = 0; pos < size;) {
        ssize_t got = pread(fd, dst + pos, size - pos, (off_t)pos);
        if (got < 0 && errno == EINTR) continue;
        if (got <= 0) return -EIO;
        pos += (size_t)got;
    }
    return 0;
}

int32_t bs_fd_set_nonblocking(int32_t fd, int32_t nonblock) {
    if (fd < 0) {
        return -EBADF;
    }
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags < 0) {
        return -errno;
    }
    if (nonblock != 0) {
        flags |= O_NONBLOCK;
    } else {
        flags &= ~O_NONBLOCK;
    }
    if (fcntl(fd, F_SETFL, flags) < 0) {
        return -errno;
    }
    return 0;
}

int32_t bs_fd_poll_read(int32_t fd, int32_t timeout_ms) {
    if (fd < 0) {
        return -EBADF;
    }
    struct pollfd pfd;
    pfd.fd = fd;
    pfd.events = POLLIN;
    pfd.revents = 0;
    for (;;) {
        int rc = poll(&pfd, 1, timeout_ms);
        if (rc < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -errno;
        }
        return rc;
    }
}

int32_t bs_fd_dup_cloexec(int32_t fd) {
    if (fd < 0) {
        return -EBADF;
    }
    int duped = fcntl(fd, F_DUPFD_CLOEXEC, 0);
    if (duped < 0) {
        return -errno;
    }
    return duped;
}

int32_t bs_fd_close(int32_t fd) {
    if (fd < 0) {
        return 0;
    }
    if (close(fd) < 0) {
        return -errno;
    }
    return 0;
}

int64_t bs_unix_send_fds(int32_t sockfd,
                         const uint8_t *data,
                         size_t len,
                         const int32_t *fds,
                         size_t nfds) {
    if (sockfd < 0) {
        return -EBADF;
    }
    if (nfds > BS_MAX_SCM_FDS) {
        return -EINVAL;
    }
    if (len == 0 && nfds == 0) {
        return 0;
    }
    struct iovec iov;
    uint8_t dummy = 0;
    iov.iov_base = (void *)(len > 0 ? data : &dummy);
    iov.iov_len = len > 0 ? len : 0;

    struct msghdr msg;
    memset(&msg, 0, sizeof(msg));
    msg.msg_iov = &iov;
    msg.msg_iovlen = len > 0 ? 1 : 0;

    union {
        char buf[CMSG_SPACE(sizeof(int) * BS_MAX_SCM_FDS)];
        struct cmsghdr align;
    } cmsg_buf;

    if (nfds > 0 && fds != NULL) {
        memset(&cmsg_buf, 0, sizeof(cmsg_buf));
        size_t payload = sizeof(int) * nfds;
        msg.msg_control = cmsg_buf.buf;
        msg.msg_controllen = CMSG_SPACE(payload);
        struct cmsghdr *cmsg = CMSG_FIRSTHDR(&msg);
        cmsg->cmsg_level = SOL_SOCKET;
        cmsg->cmsg_type = SCM_RIGHTS;
        cmsg->cmsg_len = CMSG_LEN(payload);
        int tmp_fds[BS_MAX_SCM_FDS];
        for (size_t i = 0; i < nfds; i++) {
            tmp_fds[i] = (int)fds[i];
        }
        memcpy(CMSG_DATA(cmsg), tmp_fds, payload);
    }

    for (;;) {
        ssize_t n = sendmsg(sockfd, &msg, MSG_NOSIGNAL);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -(int64_t)errno;
        }
        return (int64_t)n;
    }
}

int64_t bs_unix_recv_fds(int32_t sockfd,
                         uint8_t *data,
                         size_t cap,
                         int32_t *fds_out,
                         size_t fds_cap,
                         size_t *nfds_out) {
    if (nfds_out != NULL) {
        *nfds_out = 0;
    }
    if (sockfd < 0 || data == NULL || cap == 0) {
        return -EINVAL;
    }
    struct iovec iov;
    iov.iov_base = data;
    iov.iov_len = cap;

    union {
        char buf[CMSG_SPACE(sizeof(int) * BS_MAX_SCM_FDS)];
        struct cmsghdr align;
    } cmsg_buf;
    memset(&cmsg_buf, 0, sizeof(cmsg_buf));

    struct msghdr msg;
    memset(&msg, 0, sizeof(msg));
    msg.msg_iov = &iov;
    msg.msg_iovlen = 1;
    msg.msg_control = cmsg_buf.buf;
    msg.msg_controllen = sizeof(cmsg_buf.buf);

    ssize_t n;
    for (;;) {
        n = recvmsg(sockfd, &msg, MSG_CMSG_CLOEXEC);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -(int64_t)errno;
        }
        break;
    }

    size_t got = 0;
    int truncated = (msg.msg_flags & MSG_CTRUNC) != 0;
    for (struct cmsghdr *cmsg = CMSG_FIRSTHDR(&msg); cmsg != NULL;
         cmsg = CMSG_NXTHDR(&msg, cmsg)) {
        if (cmsg->cmsg_level == SOL_SOCKET && cmsg->cmsg_type == SCM_RIGHTS) {
            if (cmsg->cmsg_len < CMSG_LEN(0)) {
                continue;
            }
            size_t data_bytes = cmsg->cmsg_len - CMSG_LEN(0);
            size_t count = data_bytes / sizeof(int);
            const unsigned char *ptr = CMSG_DATA(cmsg);
            for (size_t i = 0; i < count; i++) {
                int rfd = -1;
                memcpy(&rfd, ptr + i * sizeof(int), sizeof(int));
                if (truncated) {
                    if (rfd >= 0) close(rfd);
                } else if (fds_out != NULL && got < fds_cap) {
                    fds_out[got++] = (int32_t)rfd;
                } else if (rfd >= 0) {
                    close(rfd);
                }
            }
        }
    }
    if (truncated) {
        if (nfds_out != NULL) {
            *nfds_out = 0;
        }
        return -EMSGSIZE;
    }
    if (nfds_out != NULL) {
        *nfds_out = got;
    }
    return (int64_t)n;
}

// ---------------------------------------------------------------------------
// Internal helpers for bounded buffer copy & JSON escaping
// ---------------------------------------------------------------------------

static void copy_err(uint8_t *buf, size_t cap, const char *msg) {
    if (buf == NULL || cap == 0) {
        return;
    }
    if (msg == NULL) {
        buf[0] = 0;
        return;
    }
    size_t n = strlen(msg);
    if (n >= cap) {
        n = cap - 1;
    }
    memcpy(buf, msg, n);
    buf[n] = 0;
}

static char *dup_cstr(const uint8_t *bytes, size_t len) {
    if (len > 65536 || (bytes == NULL && len != 0)) {
        return NULL;
    }
    for (size_t i = 0; i < len; i++) {
        if (bytes[i] == 0) {
            return NULL;
        }
    }
    char *s = (char *)g_malloc(len + 1);
    if (len > 0 && bytes != NULL) {
        memcpy(s, bytes, len);
    }
    s[len] = 0;
    return s;
}

static void json_append_escaped(GString *g, const char *s) {
    g_string_append_c(g, '"');
    if (s != NULL) {
        for (const unsigned char *p = (const unsigned char *)s; *p != 0; p++) {
            unsigned char c = *p;
            if (c == '"') {
                g_string_append(g, "\\\"");
            } else if (c == '\\') {
                g_string_append(g, "\\\\");
            } else if (c == '\n') {
                g_string_append(g, "\\n");
            } else if (c == '\r') {
                g_string_append(g, "\\r");
            } else if (c == '\t') {
                g_string_append(g, "\\t");
            } else if (c < 0x20) {
                g_string_append_printf(g, "\\u%04x", (unsigned)c);
            } else {
                g_string_append_c(g, (char)c);
            }
        }
    }
    g_string_append_c(g, '"');
}

static int32_t copy_gstring_out(GString *g, uint8_t *out_buf, size_t out_cap, size_t *out_len) {
    if (out_len != NULL) {
        *out_len = 0;
    }
    if (out_buf == NULL || g->len > out_cap) {
        return -ENOSPC;
    }
    if (g->len > 0) {
        memcpy(out_buf, g->str, g->len);
    }
    if (out_len != NULL) {
        *out_len = g->len;
    }
    return 0;
}

static char *make_handle_path(GDBusConnection *bus, const char *kind, const char *token) {
    const char *unique = g_dbus_connection_get_unique_name(bus);
    if (unique == NULL || unique[0] != ':') {
        return NULL;
    }
    GString *san = g_string_new(PORTAL_PATH "/");
    g_string_append(san, kind);
    g_string_append_c(san, '/');
    for (const char *p = unique + 1; *p != 0; p++) {
        g_string_append_c(san, *p == '.' ? '_' : *p);
    }
    g_string_append_c(san, '/');
    g_string_append(san, token);
    return g_string_free(san, FALSE);
}

static char *next_handle_token(void) {
    static uint64_t counter = 0;
    counter += 1;
    return g_strdup_printf("bs_%u_%llu", (unsigned)getpid(), (unsigned long long)counter);
}

typedef struct {
    GMainContext *ctx;
    GDBusConnection *bus;
    guint subscription;
    char *path;
    GHashTable *early_closed;
    gboolean ended;
} SessionWatch;

static _Thread_local SessionWatch *current_watch;

static void portal_closed(GDBusConnection *bus, const char *sender, const char *path,
                          const char *iface, const char *signal, GVariant *args, gpointer data) {
    (void)bus; (void)sender; (void)iface; (void)signal; (void)args;
    SessionWatch *w = data;
    if (g_strcmp0(path, w->path) == 0) {
        w->ended = TRUE;
    } else if (w->early_closed) {
        if (g_hash_table_size(w->early_closed) >= 256) w->ended = TRUE;
        else g_hash_table_add(w->early_closed, g_strdup(path));
    }
}

static SessionWatch *portal_session_watch(GDBusConnection *bus, char *predicted_path) {
    SessionWatch *w = g_new0(SessionWatch, 1);
    w->bus = g_object_ref(bus);
    w->path = predicted_path;
    w->early_closed = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, NULL);
    w->ctx = g_main_context_new();
    g_main_context_push_thread_default(w->ctx);
    w->subscription = g_dbus_connection_signal_subscribe(bus, PORTAL_BUS, SESSION_IFACE,
        "Closed", NULL, NULL, G_DBUS_SIGNAL_FLAGS_NONE, portal_closed, w, NULL);
    g_main_context_pop_thread_default(w->ctx);
    return w;
}

int32_t bs_portal_session_closed_poll(uint64_t handle) {
    SessionWatch *w = (SessionWatch *)(uintptr_t)handle;
    if (!w) return -EINVAL;
    for (int i = 0; i < 16 && g_main_context_iteration(w->ctx, FALSE); ++i) {}
    return w->ended || g_dbus_connection_is_closed(w->bus);
}

void bs_portal_session_closed_close(uint64_t handle) {
    SessionWatch *w = (SessionWatch *)(uintptr_t)handle;
    if (!w) return;
    if (current_watch == w) current_watch = NULL;
    g_dbus_connection_signal_unsubscribe(w->bus, w->subscription);
    g_main_context_unref(w->ctx);
    g_object_unref(w->bus);
    g_clear_pointer(&w->early_closed, g_hash_table_unref);
    g_free(w->path);
    g_free(w);
}

extern int32_t bs_pw_broken(uint64_t handle);

typedef struct {
    GMainLoop *loop;
    int eis_fd;
    const uint64_t *pw;
    size_t count;
} WaitSources;

static gboolean interrupt_wait(gpointer data) {
    WaitSources *w = data;
    struct pollfd fd = { .fd = w->eis_fd, .events = POLLRDHUP };
    gboolean stop = bs_turn_interrupted() ||
        (current_watch && bs_portal_session_closed_poll((uint64_t)(uintptr_t)current_watch)) ||
        (fd.fd >= 0 && poll(&fd, 1, 0) > 0);
    for (size_t i = 0; !stop && i < w->count; ++i) stop = bs_pw_broken(w->pw[i]);
    if (!stop) return G_SOURCE_CONTINUE;
    g_main_loop_quit(w->loop);
    return G_SOURCE_REMOVE;
}

static void run_interruptible(GMainLoop *loop, int eis_fd, const uint64_t *pw, size_t count) {
    WaitSources sources = {loop, eis_fd, pw, count};
    GSource *poller = g_timeout_source_new(8);
    g_source_set_callback(poller, interrupt_wait, &sources, NULL);
    g_source_attach(poller, g_main_loop_get_context(loop));
    g_main_loop_run(loop);
    g_source_destroy(poller);
    g_source_unref(poller);
}

typedef struct {
    GMainLoop *loop;
    const char *path;
    gboolean got_response;
    guint32 response_code;
    GVariant *results;
    gboolean timed_out;
} RequestWait;

static void on_request_response(GDBusConnection *conn,
                                const gchar *sender_name,
                                const gchar *object_path,
                                const gchar *interface_name,
                                const gchar *signal_name,
                                GVariant *parameters,
                                gpointer user_data) {
    (void)conn;
    (void)sender_name;
    (void)interface_name;
    (void)signal_name;
    RequestWait *w = (RequestWait *)user_data;
    if (w->got_response || g_strcmp0(object_path, w->path) != 0) {
        return;
    }
    if (parameters != NULL && g_variant_is_of_type(parameters, G_VARIANT_TYPE("(ua{sv})"))) {
        g_variant_get(parameters, "(u@a{sv})", &w->response_code, &w->results);
        w->got_response = TRUE;
        g_main_loop_quit(w->loop);
    }
}

static gboolean on_wait_timeout(gpointer user_data) {
    RequestWait *w = (RequestWait *)user_data;
    w->timed_out = TRUE;
    g_main_loop_quit(w->loop);
    return G_SOURCE_REMOVE;
}

typedef struct {
    GMainLoop *loop;
    GVariant *reply;
    GError *error;
    gboolean done;
} RequestMethod;

static void on_request_method_done(GObject *source, GAsyncResult *result, gpointer data) {
    RequestMethod *method = data;
    method->reply = g_dbus_connection_call_finish(G_DBUS_CONNECTION(source), result, &method->error);
    method->done = TRUE;
    g_main_loop_quit(method->loop);
}

static GVariant *call_interruptible(GDBusConnection *bus, const char *name, const char *path,
                                    const char *iface, const char *method, GVariant *params,
                                    const GVariantType *reply_type, int timeout, int eis_fd,
                                    const uint64_t *pw, size_t count, GError **error) {
    // Keep early signals queued on the caller's context until the reply identifies the request.
    g_autoptr(GMainContext) ctx = g_main_context_new();
    g_autoptr(GMainLoop) loop = g_main_loop_new(ctx, FALSE);
    g_autoptr(GCancellable) cancel = g_cancellable_new();
    RequestMethod call = { .loop = loop };
    g_main_context_push_thread_default(ctx);
    g_dbus_connection_call(bus, name, path, iface, method, params, reply_type,
        G_DBUS_CALL_FLAGS_NONE, timeout, cancel, on_request_method_done, &call);
    g_main_context_pop_thread_default(ctx);
    run_interruptible(loop, eis_fd, pw, count);
    gboolean cancelled = FALSE;
    if (!call.done) {
        cancelled = TRUE;
        g_cancellable_cancel(cancel);
        while (!call.done) g_main_context_iteration(ctx, TRUE);
    }
    if (cancelled && call.reply != NULL) {
        g_clear_pointer(&call.reply, g_variant_unref);
        if (call.error == NULL) {
            g_set_error_literal(&call.error, G_IO_ERROR, G_IO_ERROR_CANCELLED, "Operation was cancelled");
        }
    }
    if (error) *error = call.error;
    else g_clear_error(&call.error);
    return call.reply;
}

typedef struct {
    GMainLoop *loop;
    GVariant *reply;
    GUnixFDList *out_fd_list;
    GError *error;
    gboolean done;
} RequestFdMethod;

static void on_request_fd_method_done(GObject *source, GAsyncResult *result, gpointer data) {
    RequestFdMethod *method = data;
    method->reply = g_dbus_connection_call_with_unix_fd_list_finish(
        G_DBUS_CONNECTION(source), &method->out_fd_list, result, &method->error);
    method->done = TRUE;
    g_main_loop_quit(method->loop);
}

static GVariant *call_with_unix_fd_list_interruptible(
    GDBusConnection *bus, const char *name, const char *path,
    const char *iface, const char *method, GVariant *params,
    const GVariantType *reply_type, int timeout, GUnixFDList *fd_list,
    GUnixFDList **out_fd_list, int eis_fd, const uint64_t *pw, size_t count,
    GError **error) {
    if (out_fd_list) *out_fd_list = NULL;
    g_autoptr(GMainContext) ctx = g_main_context_new();
    g_autoptr(GMainLoop) loop = g_main_loop_new(ctx, FALSE);
    g_autoptr(GCancellable) cancel = g_cancellable_new();
    RequestFdMethod call = { .loop = loop };
    g_main_context_push_thread_default(ctx);
    g_dbus_connection_call_with_unix_fd_list(
        bus, name, path, iface, method, params, reply_type,
        G_DBUS_CALL_FLAGS_NONE, timeout, fd_list, cancel,
        on_request_fd_method_done, &call);
    g_main_context_pop_thread_default(ctx);
    run_interruptible(loop, eis_fd, pw, count);
    gboolean cancelled = FALSE;
    if (!call.done) {
        cancelled = TRUE;
        g_cancellable_cancel(cancel);
        while (!call.done) g_main_context_iteration(ctx, TRUE);
    }
    if (cancelled && call.reply != NULL) {
        g_clear_pointer(&call.reply, g_variant_unref);
        g_clear_object(&call.out_fd_list);
        if (call.error == NULL) {
            g_set_error_literal(&call.error, G_IO_ERROR, G_IO_ERROR_CANCELLED, "Operation was cancelled");
        }
    }
    if (call.reply == NULL) {
        g_clear_object(&call.out_fd_list);
    }
    if (out_fd_list) *out_fd_list = call.out_fd_list;
    else g_clear_object(&call.out_fd_list);
    if (error) *error = call.error;
    else g_clear_error(&call.error);
    return call.reply;
}

static int32_t portal_call_request(GDBusConnection *bus,
                                   const char *iface,
                                   const char *method,
                                   GVariant *params,
                                   const char *req_path,
                                   int32_t timeout_ms,
                                   GVariant **results_out,
                                   uint8_t *err_buf,
                                   size_t err_cap) {
    GMainContext *ctx = g_main_context_new();
    g_main_context_push_thread_default(ctx);

    RequestWait wait;
    memset(&wait, 0, sizeof(wait));
    wait.loop = g_main_loop_new(ctx, FALSE);

    // Queue signals for either request path before making the method call.
    // This private context dispatches only after we know the returned path.
    guint sub = g_dbus_connection_signal_subscribe(
        bus,
        PORTAL_BUS,
        REQUEST_IFACE,
        "Response",
        NULL,
        NULL,
        G_DBUS_SIGNAL_FLAGS_NONE,
        on_request_response,
        &wait,
        NULL);

    GError *err = NULL;
    GVariant *reply = call_interruptible(bus, PORTAL_BUS, PORTAL_PATH, iface, method, params,
        G_VARIANT_TYPE("(o)"), timeout_ms > 0 ? MIN(timeout_ms, 5000) : 5000, -1, NULL, 0, &err);

    if (reply == NULL) {
        g_dbus_connection_signal_unsubscribe(bus, sub);
        if (req_path != NULL) {
            g_dbus_connection_call(bus, PORTAL_BUS, req_path, REQUEST_IFACE, "Close",
                NULL, NULL, G_DBUS_CALL_FLAGS_NONE, 1000, NULL, NULL, NULL);
        }
        copy_err(err_buf, err_cap, err != NULL ? err->message : "portal call failed");
        g_clear_error(&err);
        g_main_loop_unref(wait.loop);
        g_main_context_pop_thread_default(ctx);
        g_main_context_unref(ctx);
        return -EIO;
    }

    g_variant_get(reply, "(&o)", &wait.path);

    GSource *timer = NULL;
    if (timeout_ms > 0) {
        timer = g_timeout_source_new((guint)timeout_ms);
        g_source_set_callback(timer, on_wait_timeout, &wait, NULL);
        g_source_attach(timer, ctx);
    }

    if (!wait.got_response) {
        run_interruptible(wait.loop, -1, NULL, 0);
    }

    if (timer != NULL) {
        g_source_destroy(timer);
        g_source_unref(timer);
    }
    g_dbus_connection_signal_unsubscribe(bus, sub);

    if (!wait.got_response) {
        g_dbus_connection_call(bus, PORTAL_BUS, wait.path, REQUEST_IFACE, "Close",
            NULL, NULL, G_DBUS_CALL_FLAGS_NONE, 1000, NULL, NULL, NULL);
    }

    g_variant_unref(reply);
    g_main_loop_unref(wait.loop);
    g_main_context_pop_thread_default(ctx);
    g_main_context_unref(ctx);

    if (!wait.got_response) {
        copy_err(err_buf, err_cap, "Portal request timed out");
        return -ETIMEDOUT;
    }
    if (wait.response_code == 1) {
        if (wait.results != NULL) {
            g_variant_unref(wait.results);
        }
        copy_err(err_buf, err_cap, "Permission was denied");
        return 1;
    }
    if (wait.response_code != 0) {
        if (wait.results != NULL) {
            g_variant_unref(wait.results);
        }
        copy_err(err_buf, err_cap, "Portal request failed");
        return -EIO;
    }
    if (results_out != NULL) {
        *results_out = wait.results;
    } else if (wait.results != NULL) {
        g_variant_unref(wait.results);
    }
    return 0;
}

// ---------------------------------------------------------------------------
// Portal API exports
// ---------------------------------------------------------------------------

int32_t bs_portal_ping(void) {
    return (int32_t)glib_major_version;
}

// Keep this connection alive between Register, CreateSession and Start.
static GDBusConnection *registered_bus;

int32_t bs_portal_register_app(const uint8_t *app_id,
                               size_t len,
                               uint8_t *err_buf,
                               size_t err_cap) {
    char *id = dup_cstr(app_id, len);
    if (id == NULL) {
        copy_err(err_buf, err_cap, "invalid app_id");
        return -EINVAL;
    }
    GError *err = NULL;
    GDBusConnection *bus = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, &err);
    if (bus == NULL) {
        copy_err(err_buf, err_cap, err != NULL ? err->message : "no session bus");
        g_clear_error(&err);
        g_free(id);
        return -EIO;
    }
    g_set_object(&registered_bus, bus);
    g_dbus_connection_set_exit_on_close(bus, FALSE);
    GVariantBuilder opts;
    g_variant_builder_init(&opts, G_VARIANT_TYPE("a{sv}"));
    GVariant *params = g_variant_new("(sa{sv})", id, &opts);
    GVariant *reply = call_interruptible(
        bus, PORTAL_BUS, PORTAL_PATH, REGISTRY_IFACE, "Register",
        params, NULL, 5000, -1, NULL, 0, &err);
    g_free(id);
    g_object_unref(bus);
    if (reply == NULL) {
        copy_err(err_buf, err_cap, err != NULL ? err->message : "Register failed");
        g_clear_error(&err);
        return -EIO;
    }
    g_variant_unref(reply);
    return 0;
}

int32_t bs_mutter_monitors(uint8_t *out_buf, size_t out_cap, size_t *out_len) {
    if (out_len != NULL) {
        *out_len = 0;
    }
    GError *err = NULL;
    GDBusConnection *bus = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, &err);
    if (bus == NULL) {
        copy_err(out_buf, out_cap, err != NULL ? err->message : "no session bus");
        g_clear_error(&err);
        return -EIO;
    }
    const char *sig = "(ua((ssss)a(siiddada{sv})a{sv})a(iiduba(ssss)a{sv})a{sv})";
    GVariant *reply = call_interruptible(
        bus, MUTTER_BUS, MUTTER_PATH, MUTTER_BUS, "GetCurrentState",
        NULL, G_VARIANT_TYPE(sig), 5000, -1, NULL, 0, &err);
    g_object_unref(bus);
    if (reply == NULL) {
        copy_err(out_buf, out_cap, err != NULL ? err->message : "GetCurrentState failed");
        g_clear_error(&err);
        return -EIO;
    }

    GVariant *logical = g_variant_get_child_value(reply, 2);
    GString *json = g_string_new("[");
    gsize n = g_variant_n_children(logical);
    for (gsize i = 0; i < n; i++) {
        GVariant *mon = g_variant_get_child_value(logical, i);
        gint32 x = 0;
        gint32 y = 0;
        g_variant_get_child(mon, 0, "i", &x);
        g_variant_get_child(mon, 1, "i", &y);
        if (i > 0) {
            g_string_append_c(json, ',');
        }
        g_string_append_printf(json, "{\"x\":%d,\"y\":%d}", (int)x, (int)y);
        g_variant_unref(mon);
    }
    g_string_append_c(json, ']');
    g_variant_unref(logical);
    g_variant_unref(reply);

    int32_t rc = copy_gstring_out(json, out_buf, out_cap, out_len);
    g_string_free(json, TRUE);
    return rc;
}

int32_t bs_portal_create_session(const uint8_t *iface,
                                 size_t iface_len,
                                 int32_t timeout_ms,
                                 uint8_t *out_buf,
                                 size_t out_cap,
                                 size_t *out_len,
                                 uint64_t *closed_watch) {
    if (closed_watch) *closed_watch = 0;
    if (out_len != NULL) {
        *out_len = 0;
    }
    char *ifname = dup_cstr(iface, iface_len);
    if (ifname == NULL) {
        copy_err(out_buf, out_cap, "invalid iface");
        return -EINVAL;
    }
    GError *err = NULL;
    GDBusConnection *bus = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, &err);
    if (bus == NULL) {
        copy_err(out_buf, out_cap, err != NULL ? err->message : "no session bus");
        g_clear_error(&err);
        g_free(ifname);
        return -EIO;
    }
    char *htok = next_handle_token();
    char *stok = next_handle_token();
    char *req_path = make_handle_path(bus, "request", htok);
    if (req_path == NULL) {
        g_free(htok);
        g_free(stok);
        g_free(ifname);
        g_object_unref(bus);
        copy_err(out_buf, out_cap, "no unique bus name");
        return -EIO;
    }

    GVariantBuilder opts;
    g_variant_builder_init(&opts, G_VARIANT_TYPE("a{sv}"));
    g_variant_builder_add(&opts, "{sv}", "handle_token", g_variant_new_string(htok));
    g_variant_builder_add(&opts, "{sv}", "session_handle_token", g_variant_new_string(stok));
    GVariant *params = g_variant_new("(a{sv})", &opts);

    SessionWatch *watch = closed_watch ?
        portal_session_watch(bus, make_handle_path(bus, "session", stok)) : NULL;
    if (watch) {
        *closed_watch = (uint64_t)(uintptr_t)watch;
        current_watch = watch;
    }
    GVariant *results = NULL;
    int32_t rc = portal_call_request(bus, ifname, "CreateSession", params, req_path, timeout_ms, &results, out_buf, out_cap);
    g_free(htok);
    g_free(stok);
    g_free(req_path);
    g_free(ifname);
    g_object_unref(bus);
    if (rc != 0) {
        return rc;
    }

    GVariant *sh = g_variant_lookup_value(results, "session_handle", NULL);
    if (sh == NULL || (!g_variant_is_of_type(sh, G_VARIANT_TYPE_STRING) &&
                       !g_variant_is_of_type(sh, G_VARIANT_TYPE_OBJECT_PATH))) {
        if (sh != NULL) {
            g_variant_unref(sh);
        }
        g_variant_unref(results);
        copy_err(out_buf, out_cap, "missing session_handle");
        return -EPROTO;
    }
    const char *path_str = g_variant_get_string(sh, NULL);
    if (!g_variant_is_object_path(path_str)) {
        g_variant_unref(sh);
        g_variant_unref(results);
        return -EPROTO;
    }
    if (watch) {
        watch->ended = watch->ended || g_hash_table_contains(watch->early_closed, path_str);
        g_clear_pointer(&watch->early_closed, g_hash_table_unref);
        g_free(watch->path);
        watch->path = g_strdup(path_str);
    }
    GString *out = g_string_new(path_str);
    rc = copy_gstring_out(out, out_buf, out_cap, out_len);
    g_string_free(out, TRUE);
    g_variant_unref(sh);
    g_variant_unref(results);
    return rc;
}

int32_t bs_portal_close_session(const uint8_t *session_path, size_t sp_len) {
    char *sp = dup_cstr(session_path, sp_len);
    if (sp == NULL) {
        return -EINVAL;
    }
    GError *err = NULL;
    GDBusConnection *bus = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, &err);
    if (bus == NULL) {
        g_clear_error(&err);
        g_free(sp);
        return -EIO;
    }
    GVariant *reply = g_dbus_connection_call_sync(
        bus, PORTAL_BUS, sp, SESSION_IFACE, "Close",
        NULL, NULL, G_DBUS_CALL_FLAGS_NONE, 2000, NULL, &err);
    g_free(sp);
    g_object_unref(bus);
    if (reply == NULL) {
        g_clear_error(&err);
        return -EIO;
    }
    g_variant_unref(reply);
    g_clear_error(&err);
    return 0;
}

int32_t bs_portal_select_devices(const uint8_t *session_path,
                                 size_t sp_len,
                                 uint32_t devices_mask,
                                 uint32_t persist_mode,
                                 const uint8_t *restore_token,
                                 size_t rt_len,
                                 int32_t timeout_ms,
                                 uint8_t *err_buf,
                                 size_t err_cap) {
    char *sp = dup_cstr(session_path, sp_len);
    if (sp == NULL) {
        copy_err(err_buf, err_cap, "invalid session path");
        return -EINVAL;
    }
    char *rt = rt_len > 0 ? dup_cstr(restore_token, rt_len) : NULL;
    if (rt_len > 0 && !rt) {
        g_free(sp);
        copy_err(err_buf, err_cap, "invalid restore token");
        return -EINVAL;
    }
    GError *err = NULL;
    GDBusConnection *bus = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, &err);
    if (bus == NULL) {
        copy_err(err_buf, err_cap, err != NULL ? err->message : "no session bus");
        g_clear_error(&err);
        g_free(sp);
        g_free(rt);
        return -EIO;
    }
    char *htok = next_handle_token();
    char *req_path = make_handle_path(bus, "request", htok);

    GVariantBuilder opts;
    g_variant_builder_init(&opts, G_VARIANT_TYPE("a{sv}"));
    g_variant_builder_add(&opts, "{sv}", "handle_token", g_variant_new_string(htok));
    g_variant_builder_add(&opts, "{sv}", "types", g_variant_new_uint32(devices_mask));
    g_variant_builder_add(&opts, "{sv}", "persist_mode", g_variant_new_uint32(persist_mode));
    if (rt != NULL) {
        g_variant_builder_add(&opts, "{sv}", "restore_token", g_variant_new_string(rt));
    }
    GVariant *params = g_variant_new("(oa{sv})", sp, &opts);
    int32_t rc = portal_call_request(bus, REMOTEDESKTOP_IFACE, "SelectDevices", params, req_path, timeout_ms, NULL, err_buf, err_cap);
    g_free(htok);
    g_free(req_path);
    g_free(sp);
    g_free(rt);
    g_object_unref(bus);
    return rc;
}

int32_t bs_portal_select_sources(const uint8_t *session_path,
                                 size_t sp_len,
                                 uint32_t source_types,
                                 int32_t multiple,
                                 uint32_t cursor_mode,
                                 int32_t has_persist,
                                 uint32_t persist_mode,
                                 const uint8_t *restore_token,
                                 size_t rt_len,
                                 int32_t timeout_ms,
                                 uint8_t *err_buf,
                                 size_t err_cap) {
    char *sp = dup_cstr(session_path, sp_len);
    if (sp == NULL) {
        copy_err(err_buf, err_cap, "invalid session path");
        return -EINVAL;
    }
    char *rt = rt_len > 0 ? dup_cstr(restore_token, rt_len) : NULL;
    if (rt_len > 0 && !rt) {
        g_free(sp);
        copy_err(err_buf, err_cap, "invalid restore token");
        return -EINVAL;
    }
    GError *err = NULL;
    GDBusConnection *bus = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, &err);
    if (bus == NULL) {
        copy_err(err_buf, err_cap, err != NULL ? err->message : "no session bus");
        g_clear_error(&err);
        g_free(sp);
        g_free(rt);
        return -EIO;
    }
    char *htok = next_handle_token();
    char *req_path = make_handle_path(bus, "request", htok);

    GVariantBuilder opts;
    g_variant_builder_init(&opts, G_VARIANT_TYPE("a{sv}"));
    g_variant_builder_add(&opts, "{sv}", "handle_token", g_variant_new_string(htok));
    g_variant_builder_add(&opts, "{sv}", "types", g_variant_new_uint32(source_types));
    g_variant_builder_add(&opts, "{sv}", "multiple", g_variant_new_boolean(multiple != 0));
    g_variant_builder_add(&opts, "{sv}", "cursor_mode", g_variant_new_uint32(cursor_mode));
    if (has_persist != 0) {
        g_variant_builder_add(&opts, "{sv}", "persist_mode", g_variant_new_uint32(persist_mode));
        if (rt != NULL) {
            g_variant_builder_add(&opts, "{sv}", "restore_token", g_variant_new_string(rt));
        }
    }
    GVariant *params = g_variant_new("(oa{sv})", sp, &opts);
    int32_t rc = portal_call_request(bus, SCREENCAST_IFACE, "SelectSources", params, req_path, timeout_ms, NULL, err_buf, err_cap);
    g_free(htok);
    g_free(req_path);
    g_free(sp);
    g_free(rt);
    g_object_unref(bus);
    return rc;
}

int32_t bs_portal_request_clipboard(const uint8_t *session_path,
                                    size_t sp_len,
                                    uint8_t *err_buf,
                                    size_t err_cap) {
    char *sp = dup_cstr(session_path, sp_len);
    if (sp == NULL) {
        copy_err(err_buf, err_cap, "invalid session path");
        return -EINVAL;
    }
    GError *err = NULL;
    GDBusConnection *bus = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, &err);
    if (bus == NULL) {
        copy_err(err_buf, err_cap, err != NULL ? err->message : "no session bus");
        g_clear_error(&err);
        g_free(sp);
        return -EIO;
    }
    GVariantBuilder opts;
    g_variant_builder_init(&opts, G_VARIANT_TYPE("a{sv}"));
    GVariant *params = g_variant_new("(oa{sv})", sp, &opts);
    GVariant *reply = call_interruptible(
        bus, PORTAL_BUS, PORTAL_PATH, CLIPBOARD_IFACE, "RequestClipboard",
        params, NULL, 5000, -1, NULL, 0, &err);
    g_free(sp);
    g_object_unref(bus);
    if (reply == NULL) {
        copy_err(err_buf, err_cap, err != NULL ? err->message : "RequestClipboard failed");
        g_clear_error(&err);
        return -EIO;
    }
    g_variant_unref(reply);
    return 0;
}

static gboolean optional_result_type(GVariant *dict, const char *key, const GVariantType *type) {
    g_autoptr(GVariant) value = g_variant_lookup_value(dict, key, NULL);
    return !value || g_variant_is_of_type(value, type);
}

int32_t bs_portal_start(const uint8_t *iface,
                        size_t iface_len,
                        const uint8_t *session_path,
                        size_t sp_len,
                        int32_t timeout_ms,
                        uint8_t *out_buf,
                        size_t out_cap,
                        size_t *out_len) {
    if (out_len != NULL) {
        *out_len = 0;
    }
    char *ifname = dup_cstr(iface, iface_len);
    char *sp = dup_cstr(session_path, sp_len);
    if (ifname == NULL || sp == NULL) {
        g_free(ifname);
        g_free(sp);
        copy_err(out_buf, out_cap, "invalid args");
        return -EINVAL;
    }
    GError *err = NULL;
    GDBusConnection *bus = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, &err);
    if (bus == NULL) {
        copy_err(out_buf, out_cap, err != NULL ? err->message : "no session bus");
        g_clear_error(&err);
        g_free(ifname);
        g_free(sp);
        return -EIO;
    }
    char *htok = next_handle_token();
    char *req_path = make_handle_path(bus, "request", htok);

    GVariantBuilder opts;
    g_variant_builder_init(&opts, G_VARIANT_TYPE("a{sv}"));
    g_variant_builder_add(&opts, "{sv}", "handle_token", g_variant_new_string(htok));
    GVariant *params = g_variant_new("(osa{sv})", sp, "", &opts);

    GVariant *results = NULL;
    int32_t rc = portal_call_request(bus, ifname, "Start", params, req_path, timeout_ms, &results, out_buf, out_cap);
    g_free(htok);
    g_free(req_path);
    g_free(ifname);
    g_free(sp);
    g_object_unref(bus);
    if (rc != 0) {
        return rc;
    }
    if (!optional_result_type(results, "devices", G_VARIANT_TYPE_UINT32) ||
        !optional_result_type(results, "clipboard_enabled", G_VARIANT_TYPE_BOOLEAN) ||
        !optional_result_type(results, "restore_token", G_VARIANT_TYPE_STRING) ||
        !optional_result_type(results, "streams", G_VARIANT_TYPE("a(ua{sv})"))) {
        g_variant_unref(results);
        return PORTAL_START_INVALID_RESULT;
    }

    guint32 devices = 0;
    g_variant_lookup(results, "devices", "u", &devices);
    gboolean clip_enabled = FALSE;
    g_variant_lookup(results, "clipboard_enabled", "b", &clip_enabled);
    const char *restore_tok = NULL;
    g_variant_lookup(results, "restore_token", "&s", &restore_tok);
    if (restore_tok && strlen(restore_tok) > 4096) {
        g_variant_unref(results);
        return PORTAL_START_INVALID_RESULT;
    }

    GString *json = g_string_new("{");
    g_string_append_printf(json, "\"devices\":%u,\"clipboard_enabled\":%s,",
                           (unsigned)devices, clip_enabled ? "true" : "false");
    g_string_append(json, "\"restore_token\":");
    if (restore_tok != NULL && restore_tok[0] != 0) {
        json_append_escaped(json, restore_tok);
    } else {
        g_string_append(json, "null");
    }
    g_string_append(json, ",\"streams\":[");

    GVariant *streams = g_variant_lookup_value(results, "streams", G_VARIANT_TYPE("a(ua{sv})"));
    if (streams != NULL) {
        gsize n = g_variant_n_children(streams);
        for (gsize i = 0; i < n; i++) {
            GVariant *item = g_variant_get_child_value(streams, i);
            guint32 node_id = 0;
            GVariant *props = NULL;
            g_variant_get(item, "(u@a{sv})", &node_id, &props);
            if (!optional_result_type(props, "mapping_id", G_VARIANT_TYPE_STRING) ||
                !optional_result_type(props, "source_type", G_VARIANT_TYPE_UINT32) ||
                !optional_result_type(props, "position", G_VARIANT_TYPE("(ii)")) ||
                !optional_result_type(props, "size", G_VARIANT_TYPE("(ii)"))) {
                rc = PORTAL_START_INVALID_RESULT;
            }
            if (i > 0) {
                g_string_append_c(json, ',');
            }
            g_string_append_printf(json, "{\"node\":%u", (unsigned)node_id);

            const char *mapping_id = NULL;
            if (g_variant_lookup(props, "mapping_id", "&s", &mapping_id) && mapping_id != NULL) {
                g_string_append(json, ",\"mapping_id\":");
                json_append_escaped(json, mapping_id);
            }
            guint32 source_type = 0;
            if (g_variant_lookup(props, "source_type", "u", &source_type)) {
                g_string_append_printf(json, ",\"source_type\":%u", (unsigned)source_type);
            }
            gint32 px = 0, py = 0;
            if (g_variant_lookup(props, "position", "(ii)", &px, &py)) {
                g_string_append_printf(json, ",\"position\":[%d,%d]", (int)px, (int)py);
            }
            gint32 sw = 0, sh = 0;
            if (g_variant_lookup(props, "size", "(ii)", &sw, &sh)) {
                g_string_append_printf(json, ",\"size\":[%d,%d]", (int)sw, (int)sh);
            }
            g_string_append_c(json, '}');
            g_variant_unref(props);
            g_variant_unref(item);
            if (rc || json->len > out_cap) {
                rc = PORTAL_START_INVALID_RESULT;
                break;
            }
        }
        g_variant_unref(streams);
    }
    g_string_append(json, "]}");
    g_variant_unref(results);

    if (rc == 0) rc = copy_gstring_out(json, out_buf, out_cap, out_len);
    g_string_free(json, TRUE);
    // The successful Response consumed the restore token, even if the caller
    // cannot use the grant or store its serialized metadata.
    return rc == 0 ? 0 : PORTAL_START_INVALID_RESULT;
}

static int32_t call_returning_fd(const char *iface,
                                 const char *method,
                                 GVariant *params,
                                 uint8_t *err_buf,
                                 size_t err_cap) {
    GError *err = NULL;
    GDBusConnection *bus = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, &err);
    if (bus == NULL) {
        copy_err(err_buf, err_cap, err != NULL ? err->message : "no session bus");
        g_clear_error(&err);
        g_variant_unref(g_variant_ref_sink(params));
        return -EIO;
    }
    GUnixFDList *fd_list = NULL;
    GVariant *reply = call_with_unix_fd_list_interruptible(
        bus, PORTAL_BUS, PORTAL_PATH, iface, method,
        params, G_VARIANT_TYPE("(h)"),
        strcmp(iface, CLIPBOARD_IFACE) == 0 ? clip_timeout() : 2000,
        NULL, &fd_list, -1, NULL, 0, &err);
    g_object_unref(bus);
    if (reply == NULL) {
        copy_err(err_buf, err_cap, err != NULL ? err->message : "portal fd call failed");
        g_clear_error(&err);
        return -EIO;
    }
    gint32 idx = -1;
    g_variant_get(reply, "(h)", &idx);
    g_variant_unref(reply);
    if (fd_list == NULL || idx < 0) {
        if (fd_list != NULL) {
            g_object_unref(fd_list);
        }
        copy_err(err_buf, err_cap, "missing unix fd");
        return -EPROTO;
    }
    int fd = g_unix_fd_list_get(fd_list, idx, &err);
    g_object_unref(fd_list);
    if (fd < 0) {
        copy_err(err_buf, err_cap, err != NULL ? err->message : "fd extract failed");
        g_clear_error(&err);
        return -EIO;
    }
    int clo = fcntl(fd, F_DUPFD_CLOEXEC, 0);
    close(fd);
    if (clo < 0) {
        return -errno;
    }
    return clo;
}

typedef struct {
    GMainContext *ctx;
    GCancellable *cancel;
    gboolean done;
    int fd;
} PortalFdRequest;

static void portal_fd_done(GObject *source, GAsyncResult *result, gpointer data) {
    PortalFdRequest *req = data;
    g_autoptr(GUnixFDList) fds = NULL;
    g_autoptr(GVariant) reply = g_dbus_connection_call_with_unix_fd_list_finish(
        G_DBUS_CONNECTION(source), &fds, result, NULL);
    if (reply && fds) {
        int index = -1;
        g_variant_get(reply, "(h)", &index);
        if (index >= 0 && index < g_unix_fd_list_get_length(fds)) {
            int fd = g_unix_fd_list_get(fds, index, NULL);
            if (fd >= 0) {
                req->fd = fcntl(fd, F_DUPFD_CLOEXEC, 0);
                close(fd);
            }
        }
    }
    req->done = TRUE;
}

uint64_t bs_portal_fd_begin(const uint8_t *session_path, size_t sp_len, _Bool eis) {
    g_autofree char *sp = dup_cstr(session_path, sp_len);
    if (!sp || !g_variant_is_object_path(sp)) return 0;
    g_autoptr(GDBusConnection) bus = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, NULL);
    if (!bus) return 0;
    PortalFdRequest *req = g_new0(PortalFdRequest, 1);
    req->ctx = g_main_context_new();
    req->cancel = g_cancellable_new();
    req->fd = -1;
    GVariantBuilder opts;
    g_variant_builder_init(&opts, G_VARIANT_TYPE("a{sv}"));
    g_main_context_push_thread_default(req->ctx);
    g_dbus_connection_call_with_unix_fd_list(bus, PORTAL_BUS, PORTAL_PATH,
        eis ? REMOTEDESKTOP_IFACE : SCREENCAST_IFACE,
        eis ? "ConnectToEIS" : "OpenPipeWireRemote",
        g_variant_new("(oa{sv})", sp, &opts), G_VARIANT_TYPE("(h)"),
        G_DBUS_CALL_FLAGS_NONE, 2000, NULL, req->cancel, portal_fd_done, req);
    g_main_context_pop_thread_default(req->ctx);
    return (uint64_t)(uintptr_t)req;
}

int32_t bs_portal_fd_poll(uint64_t handle, int32_t *fd) {
    PortalFdRequest *req = (PortalFdRequest *)(uintptr_t)handle;
    if (!req || !fd) return -EINVAL;
    while (!req->done && g_main_context_iteration(req->ctx, FALSE)) {}
    if (!req->done) return 0;
    if (req->fd < 0) return -EIO;
    *fd = req->fd;
    req->fd = -1;
    return 1;
}

void bs_portal_fd_close(uint64_t handle) {
    PortalFdRequest *req = (PortalFdRequest *)(uintptr_t)handle;
    if (!req) return;
    g_cancellable_cancel(req->cancel);
    while (!req->done) g_main_context_iteration(req->ctx, TRUE);
    if (req->fd >= 0) close(req->fd);
    g_object_unref(req->cancel);
    g_main_context_unref(req->ctx);
    g_free(req);
}

// ---------------------------------------------------------------------------
// Clipboard portal signal watcher & selection methods (never log contents!)
// ---------------------------------------------------------------------------

typedef struct {
    GMainContext *ctx;
    GDBusConnection *bus;
    char *session_path;
    guint sub_owner;
    guint sub_transfer;
    guint sub_closed;
    GQueue *events;
} ClipWatch;

static void clip_push_event(ClipWatch *cw, char *json_str) {
    if (g_queue_get_length(cw->events) >= 1024) {
        g_queue_clear_full(cw->events, g_free);
        g_queue_push_tail(cw->events, g_strdup("{\"kind\":\"closed\"}"));
        g_free(json_str);
        return;
    }
    g_queue_push_tail(cw->events, json_str);
}

static void on_clip_owner_changed(GDBusConnection *conn,
                                  const gchar *sender_name,
                                  const gchar *object_path,
                                  const gchar *interface_name,
                                  const gchar *signal_name,
                                  GVariant *parameters,
                                  gpointer user_data) {
    (void)conn; (void)sender_name; (void)object_path; (void)interface_name; (void)signal_name;
    ClipWatch *cw = (ClipWatch *)user_data;
    if (parameters == NULL || !g_variant_is_of_type(parameters, G_VARIANT_TYPE("(oa{sv})"))) {
        return;
    }
    const char *sp = NULL;
    GVariant *opts = NULL;
    g_variant_get(parameters, "(&o@a{sv})", &sp, &opts);
    if (sp == NULL || strcmp(sp, cw->session_path) != 0) {
        g_variant_unref(opts);
        return;
    }
    gboolean is_owner = FALSE;
    g_variant_lookup(opts, "session_is_owner", "b", &is_owner);
    GString *j = g_string_new("{\"kind\":\"owner\",\"session_is_owner\":");
    g_string_append(j, is_owner ? "true" : "false");
    g_string_append(j, ",\"mime_types\":[");
    GVariant *mimes = g_variant_lookup_value(opts, "mime_types", G_VARIANT_TYPE("as"));
    if (mimes != NULL) {
        gsize n = g_variant_n_children(mimes);
        for (gsize i = 0; i < n; i++) {
            const char *m = NULL;
            g_variant_get_child(mimes, i, "&s", &m);
            if (i > 0) {
                g_string_append_c(j, ',');
            }
            json_append_escaped(j, m);
        }
        g_variant_unref(mimes);
    }
    g_string_append(j, "]}");
    g_variant_unref(opts);
    clip_push_event(cw, g_string_free(j, FALSE));
}

static void on_clip_transfer(GDBusConnection *conn,
                             const gchar *sender_name,
                             const gchar *object_path,
                             const gchar *interface_name,
                             const gchar *signal_name,
                             GVariant *parameters,
                             gpointer user_data) {
    (void)conn; (void)sender_name; (void)object_path; (void)interface_name; (void)signal_name;
    ClipWatch *cw = (ClipWatch *)user_data;
    if (parameters == NULL || !g_variant_is_of_type(parameters, G_VARIANT_TYPE("(osu)"))) {
        return;
    }
    const char *sp = NULL;
    const char *mime = NULL;
    guint32 serial = 0;
    g_variant_get(parameters, "(&o&su)", &sp, &mime, &serial);
    if (sp == NULL || strcmp(sp, cw->session_path) != 0) {
        return;
    }
    GString *j = g_string_new("{\"kind\":\"transfer\",\"mime\":");
    json_append_escaped(j, mime);
    g_string_append_printf(j, ",\"serial\":%u}", (unsigned)serial);
    clip_push_event(cw, g_string_free(j, FALSE));
}

static void on_session_closed(GDBusConnection *conn,
                              const gchar *sender_name,
                              const gchar *object_path,
                              const gchar *interface_name,
                              const gchar *signal_name,
                              GVariant *parameters,
                              gpointer user_data) {
    (void)conn; (void)sender_name; (void)object_path; (void)interface_name; (void)signal_name; (void)parameters;
    ClipWatch *cw = (ClipWatch *)user_data;
    clip_push_event(cw, g_strdup("{\"kind\":\"closed\"}"));
}

uint64_t bs_clip_watch_open(const uint8_t *session_path, size_t sp_len) {
    char *sp = dup_cstr(session_path, sp_len);
    if (sp == NULL) {
        return 0;
    }
    GDBusConnection *bus = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, NULL);
    if (bus == NULL) {
        g_free(sp);
        return 0;
    }
    ClipWatch *cw = (ClipWatch *)g_malloc0(sizeof(ClipWatch));
    cw->ctx = g_main_context_new();
    cw->bus = bus;
    cw->session_path = sp;
    cw->events = g_queue_new();

    g_main_context_push_thread_default(cw->ctx);
    cw->sub_owner = g_dbus_connection_signal_subscribe(
        bus, PORTAL_BUS, CLIPBOARD_IFACE, "SelectionOwnerChanged", PORTAL_PATH, NULL,
        G_DBUS_SIGNAL_FLAGS_NONE, on_clip_owner_changed, cw, NULL);
    cw->sub_transfer = g_dbus_connection_signal_subscribe(
        bus, PORTAL_BUS, CLIPBOARD_IFACE, "SelectionTransfer", PORTAL_PATH, NULL,
        G_DBUS_SIGNAL_FLAGS_NONE, on_clip_transfer, cw, NULL);
    cw->sub_closed = g_dbus_connection_signal_subscribe(
        bus, PORTAL_BUS, SESSION_IFACE, "Closed", sp, NULL,
        G_DBUS_SIGNAL_FLAGS_NONE, on_session_closed, cw, NULL);
    g_main_context_pop_thread_default(cw->ctx);

    return (uint64_t)(uintptr_t)cw;
}

void bs_clip_watch_close(uint64_t handle) {
    if (handle == 0) {
        return;
    }
    ClipWatch *cw = (ClipWatch *)(uintptr_t)handle;
    g_dbus_connection_signal_unsubscribe(cw->bus, cw->sub_owner);
    g_dbus_connection_signal_unsubscribe(cw->bus, cw->sub_transfer);
    g_dbus_connection_signal_unsubscribe(cw->bus, cw->sub_closed);
    g_queue_free_full(cw->events, g_free);
    g_free(cw->session_path);
    g_object_unref(cw->bus);
    g_main_context_unref(cw->ctx);
    g_free(cw);
}

int32_t bs_clip_watch_poll(uint64_t handle,
                           int32_t timeout_ms,
                           uint8_t *out_buf,
                           size_t out_cap,
                           size_t *out_len) {
    if (out_len != NULL) {
        *out_len = 0;
    }
    if (handle == 0) {
        return -EINVAL;
    }
    ClipWatch *cw = (ClipWatch *)(uintptr_t)handle;
    g_main_context_push_thread_default(cw->ctx);
    uint64_t start_us = bs_clock_monotonic_us();
    uint64_t budget_us = timeout_ms > 0 ? (uint64_t)timeout_ms * 1000ULL : 0;
    while (g_queue_is_empty(cw->events)) {
        gboolean progressed = g_main_context_iteration(cw->ctx, FALSE);
        if (!g_queue_is_empty(cw->events)) {
            break;
        }
        if (timeout_ms <= 0) {
            if (!progressed) {
                break;
            }
            continue;
        }
        uint64_t now_us = bs_clock_monotonic_us();
        if (now_us >= start_us && (now_us - start_us) >= budget_us) {
            break;
        }
        struct timespec ts = {0, 2000000};
        nanosleep(&ts, NULL);
    }
    g_main_context_pop_thread_default(cw->ctx);

    char *ev = (char *)g_queue_pop_head(cw->events);
    if (ev == NULL) {
        return 0;
    }
    size_t n = strlen(ev);
    if (out_buf == NULL || n > out_cap) {
        g_free(ev);
        return -ENOSPC;
    }
    memcpy(out_buf, ev, n);
    if (out_len != NULL) {
        *out_len = n;
    }
    g_free(ev);
    return 1;
}

int32_t bs_clip_set_selection(const uint8_t *session_path,
                              size_t sp_len,
                              const uint8_t *mimes_nl,
                              size_t mimes_len,
                              uint8_t *err_buf,
                              size_t err_cap) {
    char *sp = dup_cstr(session_path, sp_len);
    char *mimes = dup_cstr(mimes_nl, mimes_len);
    if (sp == NULL || mimes == NULL) {
        g_free(sp);
        g_free(mimes);
        copy_err(err_buf, err_cap, "invalid args");
        return -EINVAL;
    }
    GError *err = NULL;
    GDBusConnection *bus = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, &err);
    if (bus == NULL) {
        copy_err(err_buf, err_cap, err != NULL ? err->message : "no session bus");
        g_clear_error(&err);
        g_free(sp);
        g_free(mimes);
        return -EIO;
    }
    GVariantBuilder arr;
    g_variant_builder_init(&arr, G_VARIANT_TYPE("as"));
    char **parts = g_strsplit(mimes, "\n", -1);
    for (int i = 0; parts != NULL && parts[i] != NULL; i++) {
        if (parts[i][0] != 0) {
            g_variant_builder_add(&arr, "s", parts[i]);
        }
    }
    g_strfreev(parts);

    GVariantBuilder opts;
    g_variant_builder_init(&opts, G_VARIANT_TYPE("a{sv}"));
    g_variant_builder_add(&opts, "{sv}", "mime_types", g_variant_builder_end(&arr));
    GVariant *params = g_variant_new("(oa{sv})", sp, &opts);
    GVariant *reply = call_interruptible(
        bus, PORTAL_BUS, PORTAL_PATH, CLIPBOARD_IFACE, "SetSelection",
        params, NULL, clip_timeout(), -1, NULL, 0, &err);
    g_free(sp);
    g_free(mimes);
    g_object_unref(bus);
    if (reply == NULL) {
        copy_err(err_buf, err_cap, err != NULL ? err->message : "SetSelection failed");
        g_clear_error(&err);
        return -EIO;
    }
    g_variant_unref(reply);
    return 0;
}

int32_t bs_clip_selection_read(const uint8_t *session_path,
                               size_t sp_len,
                               const uint8_t *mime,
                               size_t mime_len,
                               uint8_t *err_buf,
                               size_t err_cap) {
    char *sp = dup_cstr(session_path, sp_len);
    char *m = dup_cstr(mime, mime_len);
    if (sp == NULL || m == NULL) {
        g_free(sp);
        g_free(m);
        copy_err(err_buf, err_cap, "invalid args");
        return -EINVAL;
    }
    GVariant *params = g_variant_new("(os)", sp, m);
    g_free(sp);
    g_free(m);
    return call_returning_fd(CLIPBOARD_IFACE, "SelectionRead", params, err_buf, err_cap);
}

int32_t bs_clip_selection_write(const uint8_t *session_path,
                                size_t sp_len,
                                uint32_t serial,
                                uint8_t *err_buf,
                                size_t err_cap) {
    char *sp = dup_cstr(session_path, sp_len);
    if (sp == NULL) {
        copy_err(err_buf, err_cap, "invalid session path");
        return -EINVAL;
    }
    GVariant *params = g_variant_new("(ou)", sp, (guint32)serial);
    g_free(sp);
    return call_returning_fd(CLIPBOARD_IFACE, "SelectionWrite", params, err_buf, err_cap);
}

int32_t bs_clip_selection_write_done(const uint8_t *session_path,
                                     size_t sp_len,
                                     uint32_t serial,
                                     int32_t success,
                                     uint8_t *err_buf,
                                     size_t err_cap) {
    char *sp = dup_cstr(session_path, sp_len);
    if (sp == NULL) {
        copy_err(err_buf, err_cap, "invalid session path");
        return -EINVAL;
    }
    GError *err = NULL;
    GDBusConnection *bus = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, &err);
    if (bus == NULL) {
        copy_err(err_buf, err_cap, err != NULL ? err->message : "no session bus");
        g_clear_error(&err);
        g_free(sp);
        return -EIO;
    }
    GVariant *params = g_variant_new("(oub)", sp, (guint32)serial, success != 0);
    GVariant *reply = call_interruptible(
        bus, PORTAL_BUS, PORTAL_PATH, CLIPBOARD_IFACE, "SelectionWriteDone",
        params, NULL, clip_timeout(), -1, NULL, 0, &err);
    g_free(sp);
    g_object_unref(bus);
    if (reply == NULL) {
        copy_err(err_buf, err_cap, err != NULL ? err->message : "SelectionWriteDone failed");
        g_clear_error(&err);
        return -EIO;
    }
    g_variant_unref(reply);
    return 0;
}

// ---------------------------------------------------------------------------
// Notifications (org.freedesktop.Notifications)
// Subscribe-before-send; NO desktop-entry on approvals!
// ---------------------------------------------------------------------------

typedef struct {
    GMainLoop *loop;
    guint32 target_id;
    gboolean has_id;
    gboolean done;
    gboolean allowed;
    gboolean timed_out;
    const char *allow_action;
} NotifyWait;

static void on_notify_action(GDBusConnection *conn,
                             const gchar *sender_name,
                             const gchar *object_path,
                             const gchar *interface_name,
                             const gchar *signal_name,
                             GVariant *parameters,
                             gpointer user_data) {
    (void)conn; (void)sender_name; (void)object_path; (void)interface_name; (void)signal_name;
    NotifyWait *nw = (NotifyWait *)user_data;
    if (nw->done || parameters == NULL || !g_variant_is_of_type(parameters, G_VARIANT_TYPE("(us)"))) {
        return;
    }
    guint32 id = 0;
    const char *key = NULL;
    g_variant_get(parameters, "(u&s)", &id, &key);
    if (nw->has_id && id == nw->target_id) {
        nw->allowed = (key != NULL && nw->allow_action != NULL && strcmp(key, nw->allow_action) == 0);
        nw->done = TRUE;
        g_main_loop_quit(nw->loop);
    }
}

static void on_notify_closed(GDBusConnection *conn,
                             const gchar *sender_name,
                             const gchar *object_path,
                             const gchar *interface_name,
                             const gchar *signal_name,
                             GVariant *parameters,
                             gpointer user_data) {
    (void)conn; (void)sender_name; (void)object_path; (void)interface_name; (void)signal_name;
    NotifyWait *nw = (NotifyWait *)user_data;
    if (nw->done || parameters == NULL || !g_variant_is_of_type(parameters, G_VARIANT_TYPE("(uu)"))) {
        return;
    }
    guint32 id = 0;
    guint32 reason = 0;
    g_variant_get(parameters, "(uu)", &id, &reason);
    (void)reason;
    if (nw->has_id && id == nw->target_id) {
        nw->allowed = FALSE;
        nw->done = TRUE;
        g_main_loop_quit(nw->loop);
    }
}

static gboolean on_notify_timeout(gpointer user_data) {
    NotifyWait *nw = (NotifyWait *)user_data;
    nw->timed_out = TRUE;
    nw->done = TRUE;
    g_main_loop_quit(nw->loop);
    return G_SOURCE_REMOVE;
}

int32_t bs_notify_close(uint32_t id) {
    if (id == 0) {
        return 0;
    }
    GError *err = NULL;
    GDBusConnection *bus = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, &err);
    if (bus == NULL) {
        g_clear_error(&err);
        return -EIO;
    }
    GVariant *reply = call_interruptible(
        bus, NOTIFY_BUS, NOTIFY_PATH, NOTIFY_BUS, "CloseNotification",
        g_variant_new("(u)", (guint32)id), NULL, 2000, -1, NULL, 0, &err);
    g_object_unref(bus);
    if (reply == NULL) {
        g_clear_error(&err);
        return -EIO;
    }
    g_variant_unref(reply);
    g_clear_error(&err);
    return 0;
}

static int add_notify_actions(GVariantBuilder *actions, const char *actions_nl) {
    if (actions_nl == NULL || actions_nl[0] == 0) {
        return 0;
    }
    char **parts = g_strsplit(actions_nl, "\n", -1);
    guint count = g_strv_length(parts);
    if ((count % 2U) != 0U) {
        g_strfreev(parts);
        return -EINVAL;
    }
    for (guint i = 0; i < count; i += 2U) {
        if (parts[i][0] == 0 || parts[i + 1U][0] == 0) {
            g_strfreev(parts);
            return -EINVAL;
        }
        g_variant_builder_add(actions, "s", parts[i]);
        g_variant_builder_add(actions, "s", parts[i + 1U]);
    }
    g_strfreev(parts);
    return 0;
}

int32_t bs_notify_ask(const uint8_t *app_name,
                      size_t app_len,
                      const uint8_t *title,
                      size_t title_len,
                      const uint8_t *body,
                      size_t body_len,
                      const uint8_t *actions_nl_raw,
                      size_t actions_len,
                      const uint8_t *allow_action,
                      size_t allow_len,
                      uint8_t urgency,
                      int32_t expire_timeout,
                      int32_t timeout_ms,
                      int32_t eis_fd,
                      const uint64_t *pw,
                      size_t pw_count,
                      uint32_t *out_id) {
    const gint64 deadline = g_get_monotonic_time() + (gint64)MAX(timeout_ms, 0) * 1000;
    if (out_id != NULL) {
        *out_id = 0;
    }
    char *app = dup_cstr(app_name, app_len);
    char *t = dup_cstr(title, title_len);
    char *b = dup_cstr(body, body_len);
    char *actions_nl = dup_cstr(actions_nl_raw, actions_len);
    char *allow = dup_cstr(allow_action, allow_len);
    if (app == NULL || t == NULL || b == NULL || actions_nl == NULL || allow == NULL) {
        g_free(app);
        g_free(t);
        g_free(b);
        g_free(actions_nl);
        g_free(allow);
        return -EINVAL;
    }
    GError *err = NULL;
    GDBusConnection *bus = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, &err);
    if (bus == NULL) {
        g_clear_error(&err);
        g_free(app);
        g_free(t);
        g_free(b);
        g_free(actions_nl);
        g_free(allow);
        return -EIO;
    }

    GMainContext *ctx = g_main_context_new();
    g_main_context_push_thread_default(ctx);

    NotifyWait nw;
    memset(&nw, 0, sizeof(nw));
    nw.loop = g_main_loop_new(ctx, FALSE);
    nw.allow_action = allow;

    // Subscribe BEFORE sending Notify so no signal is missed.
    guint sub_act = g_dbus_connection_signal_subscribe(
        bus, NOTIFY_BUS, NOTIFY_BUS, "ActionInvoked", NOTIFY_PATH, NULL,
        G_DBUS_SIGNAL_FLAGS_NONE, on_notify_action, &nw, NULL);
    guint sub_cls = g_dbus_connection_signal_subscribe(
        bus, NOTIFY_BUS, NOTIFY_BUS, "NotificationClosed", NOTIFY_PATH, NULL,
        G_DBUS_SIGNAL_FLAGS_NONE, on_notify_closed, &nw, NULL);

    GVariantBuilder actions;
    g_variant_builder_init(&actions, G_VARIANT_TYPE("as"));
    int actions_rc = add_notify_actions(&actions, actions_nl);
    if (actions_rc < 0) {
        g_dbus_connection_signal_unsubscribe(bus, sub_act);
        g_dbus_connection_signal_unsubscribe(bus, sub_cls);
        g_main_loop_unref(nw.loop);
        g_main_context_pop_thread_default(ctx);
        g_main_context_unref(ctx);
        g_object_unref(bus);
        g_free(app);
        g_free(t);
        g_free(b);
        g_free(actions_nl);
        g_free(allow);
        return actions_rc;
    }

    // Blood supplies urgency and every action; no desktop-entry hint is added here.
    GVariantBuilder hints;
    g_variant_builder_init(&hints, G_VARIANT_TYPE("a{sv}"));
    g_variant_builder_add(&hints, "{sv}", "urgency", g_variant_new_byte(urgency));

    GVariant *params = g_variant_new(
        "(susssasa{sv}i)",
        app,
        (guint32)0,
        "",
        t,
        b,
        &actions,
        &hints,
        (gint32)expire_timeout);
    g_free(app);
    g_free(t);
    g_free(b);
    g_free(actions_nl);

    g_autoptr(GError) call_error = NULL;
    gint64 remaining = deadline - g_get_monotonic_time();
    int method_timeout = timeout_ms > 0 ? (int)CLAMP((remaining + 999) / 1000, 1, 5000) : 5000;
    GVariant *reply = call_interruptible(
        bus, NOTIFY_BUS, NOTIFY_PATH, NOTIFY_BUS, "Notify",
        params, G_VARIANT_TYPE("(u)"), method_timeout, eis_fd, pw, pw_count, &call_error);
    if (reply == NULL) {
        g_dbus_connection_signal_unsubscribe(bus, sub_act);
        g_dbus_connection_signal_unsubscribe(bus, sub_cls);
        g_main_loop_unref(nw.loop);
        g_main_context_pop_thread_default(ctx);
        g_main_context_unref(ctx);
        g_object_unref(bus);
        g_free(allow);
        return g_error_matches(call_error, G_IO_ERROR, G_IO_ERROR_CANCELLED) ||
            (timeout_ms > 0 && g_get_monotonic_time() >= deadline) ? 2 : -EIO;
    }
    g_variant_get(reply, "(u)", &nw.target_id);
    g_variant_unref(reply);
    nw.has_id = TRUE;
    if (out_id != NULL) {
        *out_id = nw.target_id;
    }

    GSource *timer = NULL;
    if (timeout_ms > 0 && g_get_monotonic_time() < deadline) {
        timer = g_timeout_source_new(0);
        g_source_set_ready_time(timer, deadline);
        g_source_set_callback(timer, on_notify_timeout, &nw, NULL);
        g_source_attach(timer, ctx);
    }

    if (timer != NULL) {
        run_interruptible(nw.loop, eis_fd, pw, pw_count);
    }

    if (timer != NULL) {
        g_source_destroy(timer);
        g_source_unref(timer);
    }
    g_dbus_connection_signal_unsubscribe(bus, sub_act);
    g_dbus_connection_signal_unsubscribe(bus, sub_cls);

    g_main_loop_unref(nw.loop);
    g_main_context_pop_thread_default(ctx);
    g_main_context_unref(ctx);
    g_object_unref(bus);
    g_free(allow);
    if (nw.timed_out || !nw.done || g_get_monotonic_time() >= deadline) {
        return 2;
    }
    return nw.allowed ? 1 : 0;
}

int32_t bs_notify_show(const uint8_t *app_name,
                       size_t app_len,
                       uint32_t replaces_id,
                       const uint8_t *title,
                       size_t title_len,
                       const uint8_t *body,
                       size_t body_len,
                       const uint8_t *actions_nl_raw,
                       size_t actions_len,
                       const uint8_t *desktop_entry,
                       size_t de_len,
                       int32_t expire_timeout,
                       uint32_t *out_id) {
    if (out_id != NULL) {
        *out_id = replaces_id;
    }
    char *app = dup_cstr(app_name, app_len);
    char *t = dup_cstr(title, title_len);
    char *b = dup_cstr(body, body_len);
    char *actions_nl = dup_cstr(actions_nl_raw, actions_len);
    char *de = de_len > 0 ? dup_cstr(desktop_entry, de_len) : NULL;
    if (app == NULL || t == NULL || b == NULL || actions_nl == NULL || (de_len > 0 && !de)) {
        g_free(app);
        g_free(t);
        g_free(b);
        g_free(actions_nl);
        g_free(de);
        return -EINVAL;
    }
    GError *err = NULL;
    GDBusConnection *bus = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, &err);
    if (bus == NULL) {
        g_clear_error(&err);
        g_free(app);
        g_free(t);
        g_free(b);
        g_free(actions_nl);
        g_free(de);
        return -EIO;
    }
    GVariantBuilder actions;
    g_variant_builder_init(&actions, G_VARIANT_TYPE("as"));
    int actions_rc = add_notify_actions(&actions, actions_nl);
    if (actions_rc < 0) {
        g_object_unref(bus);
        g_free(app);
        g_free(t);
        g_free(b);
        g_free(actions_nl);
        g_free(de);
        return actions_rc;
    }
    GVariantBuilder hints;
    g_variant_builder_init(&hints, G_VARIANT_TYPE("a{sv}"));
    if (de != NULL) {
        g_variant_builder_add(&hints, "{sv}", "desktop-entry", g_variant_new_string(de));
    }
    GVariant *params = g_variant_new(
        "(susssasa{sv}i)",
        app,
        (guint32)replaces_id,
        "",
        t,
        b,
        &actions,
        &hints,
        (gint32)expire_timeout);
    g_free(app);
    g_free(t);
    g_free(b);
    g_free(actions_nl);
    g_free(de);

    GVariant *reply = call_interruptible(
        bus, NOTIFY_BUS, NOTIFY_PATH, NOTIFY_BUS, "Notify",
        params, G_VARIANT_TYPE("(u)"), 5000, -1, NULL, 0, &err);
    g_object_unref(bus);
    if (reply == NULL) {
        g_clear_error(&err);
        return -EIO;
    }
    guint32 nid = 0;
    g_variant_get(reply, "(u)", &nid);
    g_variant_unref(reply);
    g_clear_error(&err);
    if (out_id != NULL) {
        *out_id = nid;
    }
    return 0;
}

// ---------------------------------------------------------------------------
// GlobalShortcuts (orb toggle convenience, NOT a kill path)
// ---------------------------------------------------------------------------

typedef struct {
    GMainContext *ctx;
    GDBusConnection *bus;
    char *session_path;
    guint sub_activated;
    GQueue *ids;
} ShortcutsWatch;

static void on_shortcut_activated(GDBusConnection *conn,
                                  const gchar *sender_name,
                                  const gchar *object_path,
                                  const gchar *interface_name,
                                  const gchar *signal_name,
                                  GVariant *parameters,
                                  gpointer user_data) {
    (void)conn; (void)sender_name; (void)object_path; (void)interface_name; (void)signal_name;
    ShortcutsWatch *sw = (ShortcutsWatch *)user_data;
    if (parameters == NULL || !g_variant_is_of_type(parameters, G_VARIANT_TYPE("(osta{sv})"))) {
        return;
    }
    const char *sp = NULL;
    const char *sid = NULL;
    guint64 ts = 0;
    g_variant_get(parameters, "(&o&st@a{sv})", &sp, &sid, &ts, NULL);
    (void)ts;
    if (sp != NULL && sid != NULL && strcmp(sp, sw->session_path) == 0) {
        if (g_queue_get_length(sw->ids) < 64) {
            g_queue_push_tail(sw->ids, g_strdup(sid));
        }
    }
}

uint64_t bs_shortcuts_open(const uint8_t *shortcut_id,
                           size_t id_len,
                           const uint8_t *desc,
                           size_t desc_len,
                           const uint8_t *trigger,
                           size_t trig_len,
                           int32_t timeout_ms,
                           uint8_t *out_buf,
                           size_t out_cap,
                           size_t *out_len) {
    if (out_len != NULL) {
        *out_len = 0;
    }
    char *sid = dup_cstr(shortcut_id, id_len);
    char *d = dup_cstr(desc, desc_len);
    char *tr = dup_cstr(trigger, trig_len);
    if (sid == NULL || d == NULL || tr == NULL) {
        g_free(sid);
        g_free(d);
        g_free(tr);
        return 0;
    }
    uint8_t sp_buf[512];
    size_t sp_len = 0;
    int32_t rc = bs_portal_create_session(
        (const uint8_t *)SHORTCUTS_IFACE, strlen(SHORTCUTS_IFACE),
        timeout_ms, sp_buf, sizeof(sp_buf) - 1, &sp_len, NULL);
    if (rc != 0 || sp_len == 0) {
        g_free(sid);
        g_free(d);
        g_free(tr);
        return 0;
    }
    sp_buf[sp_len] = 0;
    GDBusConnection *bus = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, NULL);
    if (bus == NULL) {
        g_free(sid);
        g_free(d);
        g_free(tr);
        return 0;
    }

    ShortcutsWatch *sw = (ShortcutsWatch *)g_malloc0(sizeof(ShortcutsWatch));
    sw->ctx = g_main_context_new();
    sw->bus = bus;
    sw->session_path = g_strdup((const char *)sp_buf);
    sw->ids = g_queue_new();

    g_main_context_push_thread_default(sw->ctx);
    sw->sub_activated = g_dbus_connection_signal_subscribe(
        bus, PORTAL_BUS, SHORTCUTS_IFACE, "Activated", PORTAL_PATH, NULL,
        G_DBUS_SIGNAL_FLAGS_NONE, on_shortcut_activated, sw, NULL);
    g_main_context_pop_thread_default(sw->ctx);

    char *htok = next_handle_token();
    char *req_path = make_handle_path(bus, "request", htok);

    GVariantBuilder info;
    g_variant_builder_init(&info, G_VARIANT_TYPE("a{sv}"));
    g_variant_builder_add(&info, "{sv}", "description", g_variant_new_string(d));
    g_variant_builder_add(&info, "{sv}", "preferred_trigger", g_variant_new_string(tr));

    GVariantBuilder list;
    g_variant_builder_init(&list, G_VARIANT_TYPE("a(sa{sv})"));
    g_variant_builder_add(&list, "(sa{sv})", sid, &info);

    GVariantBuilder opts;
    g_variant_builder_init(&opts, G_VARIANT_TYPE("a{sv}"));
    g_variant_builder_add(&opts, "{sv}", "handle_token", g_variant_new_string(htok));

    GVariant *params = g_variant_new("(oa(sa{sv})sa{sv})", sw->session_path, &list, "", &opts);
    GVariant *results = NULL;
    rc = portal_call_request(bus, SHORTCUTS_IFACE, "BindShortcuts", params, req_path, timeout_ms, &results, out_buf, out_cap);
    g_free(htok);
    g_free(req_path);
    g_free(sid);
    g_free(d);
    g_free(tr);

    if (rc != 0) {
        g_dbus_connection_signal_unsubscribe(bus, sw->sub_activated);
        g_queue_free_full(sw->ids, g_free);
        g_free(sw->session_path);
        g_object_unref(sw->bus);
        g_main_context_unref(sw->ctx);
        g_free(sw);
        return 0;
    }

    if (results != NULL) {
        GVariant *sc = g_variant_lookup_value(results, "shortcuts", G_VARIANT_TYPE("a(sa{sv})"));
        if (sc != NULL && g_variant_n_children(sc) > 0) {
            GVariant *first = g_variant_get_child_value(sc, 0);
            const char *id0 = NULL;
            GVariant *props = NULL;
            g_variant_get(first, "(&s@a{sv})", &id0, &props);
            const char *td = NULL;
            if (g_variant_lookup(props, "trigger_description", "&s", &td) && td != NULL) {
                GString *gs = g_string_new(td);
                copy_gstring_out(gs, out_buf, out_cap, out_len);
                g_string_free(gs, TRUE);
            }
            g_variant_unref(props);
            g_variant_unref(first);
            g_variant_unref(sc);
        }
        g_variant_unref(results);
    }
    return (uint64_t)(uintptr_t)sw;
}

int32_t bs_shortcuts_poll(uint64_t handle,
                          int32_t timeout_ms,
                          uint8_t *out_buf,
                          size_t out_cap,
                          size_t *out_len) {
    if (out_len != NULL) {
        *out_len = 0;
    }
    if (handle == 0) {
        return -EINVAL;
    }
    ShortcutsWatch *sw = (ShortcutsWatch *)(uintptr_t)handle;
    g_main_context_push_thread_default(sw->ctx);
    uint64_t start_us = bs_clock_monotonic_us();
    uint64_t budget_us = timeout_ms > 0 ? (uint64_t)timeout_ms * 1000ULL : 0;
    while (g_queue_is_empty(sw->ids)) {
        gboolean progressed = g_main_context_iteration(sw->ctx, FALSE);
        if (!g_queue_is_empty(sw->ids) || timeout_ms <= 0) {
            if (!progressed || timeout_ms <= 0) {
                break;
            }
        }
        uint64_t now_us = bs_clock_monotonic_us();
        if (now_us >= start_us && (now_us - start_us) >= budget_us) {
            break;
        }
        struct timespec ts = {0, 2000000};
        nanosleep(&ts, NULL);
    }
    g_main_context_pop_thread_default(sw->ctx);

    char *sid = (char *)g_queue_pop_head(sw->ids);
    if (sid == NULL) {
        return 0;
    }
    size_t n = strlen(sid);
    if (out_buf == NULL || n > out_cap) {
        g_free(sid);
        return -ENOSPC;
    }
    memcpy(out_buf, sid, n);
    if (out_len != NULL) {
        *out_len = n;
    }
    g_free(sid);
    return 1;
}

void bs_shortcuts_close(uint64_t handle) {
    if (handle == 0) {
        return;
    }
    ShortcutsWatch *sw = (ShortcutsWatch *)(uintptr_t)handle;
    g_dbus_connection_signal_unsubscribe(sw->bus, sw->sub_activated);
    bs_portal_close_session((const uint8_t *)sw->session_path, strlen(sw->session_path));
    g_queue_free_full(sw->ids, g_free);
    g_free(sw->session_path);
    g_object_unref(sw->bus);
    g_main_context_unref(sw->ctx);
    g_free(sw);
}

// ---------------------------------------------------------------------------
// Mechanical POSIX FD, anchored directory, token, Unix socket & subprocess helpers
// (Zero policy in C: paths, limits, UID equality, and error semantics live in Blood.)
// ---------------------------------------------------------------------------

uint32_t bs_getuid(void) {
    return (uint32_t)getuid();
}

void bs_sleep_ms(uint32_t ms) {
    if (ms == 0) {
        return;
    }
    struct timespec req;
    req.tv_sec = (time_t)(ms / 1000U);
    req.tv_nsec = (long)((ms % 1000U) * 1000000U);
    while (nanosleep(&req, &req) < 0 && errno == EINTR) {
    }
}

int64_t bs_fd_read(int32_t fd, uint8_t *dst, size_t cap) {
    if (fd < 0 || (dst == NULL && cap > 0)) {
        return -EINVAL;
    }
    if (cap == 0) {
        return 0;
    }
    for (;;) {
        ssize_t n = read(fd, dst, cap);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -(int64_t)errno;
        }
        return (int64_t)n;
    }
}

int64_t bs_fd_write(int32_t fd, const uint8_t *src, size_t len) {
    if (fd < 0 || (src == NULL && len > 0)) {
        return -EINVAL;
    }
    if (len == 0) {
        return 0;
    }
    for (;;) {
        ssize_t n = write(fd, src, len);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -(int64_t)errno;
        }
        return (int64_t)n;
    }
}

int32_t bs_unix_socketpair(int32_t nonblock, int32_t *fd0_out, int32_t *fd1_out) {
    if (fd0_out == NULL || fd1_out == NULL) {
        return -EINVAL;
    }
    *fd0_out = -1;
    *fd1_out = -1;
    int flags = SOCK_STREAM | SOCK_CLOEXEC;
    if (nonblock != 0) {
        flags |= SOCK_NONBLOCK;
    }
    int fds[2] = {-1, -1};
    if (socketpair(AF_UNIX, flags, 0, fds) < 0) {
        return -errno;
    }
    *fd0_out = (int32_t)fds[0];
    *fd1_out = (int32_t)fds[1];
    return 0;
}

int32_t bs_unix_peer_cred(int32_t fd, uint32_t *uid_out, uint32_t *gid_out, int32_t *pid_out) {
    if (fd < 0) {
        return -EBADF;
    }
    struct ucred cred;
    memset(&cred, 0, sizeof(cred));
    socklen_t len = (socklen_t)sizeof(cred);
    if (getsockopt(fd, SOL_SOCKET, SO_PEERCRED, &cred, &len) < 0) {
        return -errno;
    }
    if (uid_out != NULL) *uid_out = (uint32_t)cred.uid;
    if (gid_out != NULL) *gid_out = (uint32_t)cred.gid;
    if (pid_out != NULL) *pid_out = (int32_t)cred.pid;
    return 0;
}

static int valid_single_component(const char *s) {
    if (s == NULL || s[0] == 0) {
        return 0;
    }
    if (strcmp(s, ".") == 0 || strcmp(s, "..") == 0) {
        return 0;
    }
    for (const char *p = s; *p != 0; p++) {
        if (*p == '/' || *p == '\\') {
            return 0;
        }
    }
    return 1;
}

// Opens base_dir component-by-component with O_DIRECTORY|O_NOFOLLOW from '/' (absolute)
// or AT_FDCWD (relative), then opens/creates sub_dir with 0700 and verifies fstat owner+0700.
static int open_anchored_0700_dir(const char *base_dir,
                                  const char *sub_dir,
                                  int create_sub,
                                  gboolean create_base,
                                  uint8_t *err_buf,
                                  size_t err_cap) {
    if (base_dir == NULL || base_dir[0] == 0 || !valid_single_component(sub_dir)) {
        copy_err(err_buf, err_cap, "invalid directory path");
        return -EINVAL;
    }
    int cur_fd = -1;
    const char *p = base_dir;
    if (*p == '/') {
        cur_fd = open("/", O_RDONLY | O_DIRECTORY | O_CLOEXEC);
        if (cur_fd < 0) {
            int e = errno;
            copy_err(err_buf, err_cap, "failed to open root");
            return -e;
        }
        while (*p == '/') p++;
    } else {
        cur_fd = open(".", O_RDONLY | O_DIRECTORY | O_CLOEXEC);
        if (cur_fd < 0) {
            int e = errno;
            copy_err(err_buf, err_cap, "failed to open cwd");
            return -e;
        }
    }

    while (*p != 0) {
        const char *start = p;
        while (*p != 0 && *p != '/') p++;
        size_t clen = (size_t)(p - start);
        while (*p == '/') p++;
        if (clen == 0 || clen > 255) {
            close(cur_fd);
            copy_err(err_buf, err_cap, "invalid path component");
            return -EINVAL;
        }
        char comp[256];
        memcpy(comp, start, clen);
        comp[clen] = 0;
        if (strcmp(comp, ".") == 0 || strcmp(comp, "..") == 0) {
            close(cur_fd);
            copy_err(err_buf, err_cap, "dot path component rejected");
            return -EINVAL;
        }
        int next_fd = openat(cur_fd, comp, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
        if (next_fd < 0 && errno == ENOENT && create_base) {
            struct stat parent;
            if (fstat(cur_fd, &parent) < 0 || parent.st_uid != getuid() || (parent.st_mode & 0022)) {
                close(cur_fd);
                copy_err(err_buf, err_cap, "unsafe parent for state directory");
                return -EPERM;
            }
            if (mkdirat(cur_fd, comp, 0700) == 0 || errno == EEXIST) {
                next_fd = openat(cur_fd, comp, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
                if (next_fd >= 0) {
                    struct stat created;
                    if (fstat(next_fd, &created) < 0 || created.st_uid != getuid() || (created.st_mode & 0022)) {
                        close(next_fd);
                        close(cur_fd);
                        copy_err(err_buf, err_cap, "unsafe state directory");
                        return -EPERM;
                    }
                    (void)fsync(cur_fd);
                }
            }
        }
        if (next_fd < 0) {
            int e = errno;
            close(cur_fd);
            copy_err(err_buf, err_cap, e == ELOOP ? "symlink in directory path" : "cannot open base dir");
            return -e;
        }
        close(cur_fd);
        cur_fd = next_fd;
    }

    int sub_fd = openat(cur_fd, sub_dir, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
    if (sub_fd < 0 && errno == ENOENT && create_sub) {
        if (mkdirat(cur_fd, sub_dir, 0700) < 0 && errno != EEXIST) {
            int e = errno;
            close(cur_fd);
            copy_err(err_buf, err_cap, "mkdirat failed");
            return -e;
        }
        sub_fd = openat(cur_fd, sub_dir, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
        if (sub_fd >= 0) {
            (void)fsync(cur_fd);
        }
    }
    int open_err = errno;
    close(cur_fd);
    if (sub_fd < 0) {
        copy_err(err_buf, err_cap, open_err == ELOOP ? "symlink directory rejected" : "cannot open target dir");
        return -open_err;
    }

    struct stat st;
    if (fstat(sub_fd, &st) < 0) {
        int e = errno;
        close(sub_fd);
        copy_err(err_buf, err_cap, "fstat dir failed");
        return -e;
    }
    if (!S_ISDIR(st.st_mode)) {
        close(sub_fd);
        copy_err(err_buf, err_cap, "target is not a directory");
        return -ENOTDIR;
    }
    if (st.st_uid != getuid()) {
        close(sub_fd);
        copy_err(err_buf, err_cap, "directory owner mismatch");
        return -EPERM;
    }
    if ((st.st_mode & 0777) != 0700) {
        close(sub_fd);
        copy_err(err_buf, err_cap, "directory mode must be 0700");
        return -EPERM;
    }
    return sub_fd;
}

int32_t bs_secure_token_write(const uint8_t *base_dir,
                              size_t base_len,
                              const uint8_t *sub_dir,
                              size_t sub_len,
                              const uint8_t *file_name,
                              size_t file_len,
                              const uint8_t *data,
                              size_t data_len,
                              uint8_t *err_buf,
                              size_t err_cap) {
    char *base = dup_cstr(base_dir, base_len);
    char *sub = dup_cstr(sub_dir, sub_len);
    char *fname = dup_cstr(file_name, file_len);
    if (base == NULL || sub == NULL || fname == NULL || !valid_single_component(fname) || data_len > 65536) {
        g_free(base);
        g_free(sub);
        g_free(fname);
        copy_err(err_buf, err_cap, "invalid token write arguments");
        return -EINVAL;
    }

    int dirfd = open_anchored_0700_dir(base, sub, 1, TRUE, err_buf, err_cap);
    g_free(base);
    g_free(sub);
    if (dirfd < 0) {
        g_free(fname);
        return dirfd;
    }

    static uint64_t tmp_seq = 0;
    tmp_seq += 1;
    char tmp_name[320];
    int tn = snprintf(tmp_name, sizeof(tmp_name), ".%s.tmp.%u.%llu",
                      fname, (unsigned)getpid(), (unsigned long long)tmp_seq);
    if (tn <= 0 || (size_t)tn >= sizeof(tmp_name)) {
        close(dirfd);
        g_free(fname);
        copy_err(err_buf, err_cap, "token filename too long");
        return -ENAMETOOLONG;
    }

    int fd = openat(dirfd, tmp_name, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0600);
    if (fd < 0) {
        int e = errno;
        close(dirfd);
        g_free(fname);
        copy_err(err_buf, err_cap, "openat staging token failed");
        return -e;
    }

    // Explicitly enforce 0600 even under permissive umask.
    (void)fchmod(fd, 0600);

    size_t written = 0;
    while (written < data_len) {
        ssize_t n = write(fd, data + written, data_len - written);
        if (n < 0) {
            if (errno == EINTR) continue;
            int e = errno;
            close(fd);
            unlinkat(dirfd, tmp_name, 0);
            close(dirfd);
            g_free(fname);
            copy_err(err_buf, err_cap, "token write failed");
            return -e;
        }
        written += (size_t)n;
    }
    if (fsync(fd) < 0) {
        int e = errno;
        close(fd);
        unlinkat(dirfd, tmp_name, 0);
        close(dirfd);
        g_free(fname);
        copy_err(err_buf, err_cap, "token fsync failed");
        return -e;
    }
    close(fd);

    if (renameat(dirfd, tmp_name, dirfd, fname) < 0) {
        int e = errno;
        unlinkat(dirfd, tmp_name, 0);
        close(dirfd);
        g_free(fname);
        copy_err(err_buf, err_cap, "token renameat failed");
        return -e;
    }
    (void)fsync(dirfd);
    close(dirfd);
    g_free(fname);
    return 0;
}

static int secure_token_metadata(const struct stat *st, uid_t owner, uint8_t *err_buf, size_t err_cap) {
    if (!S_ISREG(st->st_mode)) {
        copy_err(err_buf, err_cap, "token is not a regular file");
        return -EPERM;
    }
    if (st->st_uid != owner) {
        copy_err(err_buf, err_cap, "token owner mismatch");
        return -EPERM;
    }
    if ((st->st_mode & 0777) != 0600) {
        copy_err(err_buf, err_cap, "token mode must be 0600");
        return -EPERM;
    }
    if (st->st_nlink != 1) {
        copy_err(err_buf, err_cap, "token hardlink rejected (nlink != 1)");
        return -EPERM;
    }
    return 0;
}

// Returns: 0 = read ok, 1 = not found (ENOENT), <0 = security/IO error.
int32_t bs_secure_token_read(const uint8_t *base_dir,
                             size_t base_len,
                             const uint8_t *sub_dir,
                             size_t sub_len,
                             const uint8_t *file_name,
                             size_t file_len,
                             uint8_t *out_buf,
                             size_t out_cap,
                             size_t *out_len,
                             uint8_t *err_buf,
                             size_t err_cap) {
    if (out_len != NULL) {
        *out_len = 0;
    }
    char *base = dup_cstr(base_dir, base_len);
    char *sub = dup_cstr(sub_dir, sub_len);
    char *fname = dup_cstr(file_name, file_len);
    if (base == NULL || sub == NULL || fname == NULL || !valid_single_component(fname) || out_buf == NULL) {
        g_free(base);
        g_free(sub);
        g_free(fname);
        copy_err(err_buf, err_cap, "invalid token read arguments");
        return -EINVAL;
    }

    int dirfd = open_anchored_0700_dir(base, sub, 0, FALSE, err_buf, err_cap);
    g_free(base);
    g_free(sub);
    if (dirfd < 0) {
        g_free(fname);
        if (dirfd == -ENOENT) {
            return 1;
        }
        return dirfd;
    }

    int fd = openat(dirfd, fname, O_RDONLY | O_NONBLOCK | O_NOFOLLOW | O_CLOEXEC);
    int open_err = errno;
    close(dirfd);
    g_free(fname);
    if (fd < 0) {
        if (open_err == ENOENT) {
            return 1;
        }
        copy_err(err_buf, err_cap, open_err == ELOOP ? "symlink token rejected" : "cannot open token");
        return -open_err;
    }

    struct stat st;
    if (fstat(fd, &st) < 0) {
        int e = errno;
        close(fd);
        copy_err(err_buf, err_cap, "fstat token failed");
        return -e;
    }
    int metadata = secure_token_metadata(&st, getuid(), err_buf, err_cap);
    if (metadata != 0) {
        close(fd);
        return metadata;
    }
    if (st.st_size < 0 || (uint64_t)st.st_size > (uint64_t)out_cap) {
        close(fd);
        copy_err(err_buf, err_cap, "token too large");
        return -ENOSPC;
    }

    size_t got = 0;
    while (got < out_cap) {
        ssize_t n = read(fd, out_buf + got, out_cap - got);
        if (n < 0) {
            if (errno == EINTR) continue;
            int e = errno;
            close(fd);
            copy_err(err_buf, err_cap, "token read error");
            return -e;
        }
        if (n == 0) {
            break;
        }
        got += (size_t)n;
    }
    close(fd);
    if (out_len != NULL) {
        *out_len = got;
    }
    return 0;
}

int32_t bs_secure_token_remove(const uint8_t *base_dir,
                               size_t base_len,
                               const uint8_t *sub_dir,
                               size_t sub_len,
                               const uint8_t *file_name,
                               size_t file_len,
                               uint8_t *err_buf,
                               size_t err_cap) {
    char *base = dup_cstr(base_dir, base_len);
    char *sub = dup_cstr(sub_dir, sub_len);
    char *fname = dup_cstr(file_name, file_len);
    if (base == NULL || sub == NULL || fname == NULL || !valid_single_component(fname)) {
        g_free(base);
        g_free(sub);
        g_free(fname);
        copy_err(err_buf, err_cap, "invalid token remove arguments");
        return -EINVAL;
    }
    int dirfd = open_anchored_0700_dir(base, sub, 0, FALSE, err_buf, err_cap);
    g_free(base);
    g_free(sub);
    if (dirfd < 0) {
        g_free(fname);
        if (dirfd == -ENOENT) {
            return 0;
        }
        return dirfd;
    }
    if (unlinkat(dirfd, fname, 0) < 0 && errno != ENOENT) {
        int e = errno;
        close(dirfd);
        g_free(fname);
        copy_err(err_buf, err_cap, "unlinkat token failed");
        return -e;
    }
    (void)fsync(dirfd);
    close(dirfd);
    g_free(fname);
    return 0;
}

int32_t bs_unix_listen_anchored(const uint8_t *base_dir,
                                size_t base_len,
                                const uint8_t *sub_dir,
                                size_t sub_len,
                                const uint8_t *sock_name,
                                size_t sock_len,
                                uint8_t *err_buf,
                                size_t err_cap) {
    signal(SIGPIPE, SIG_IGN);
    char *base = dup_cstr(base_dir, base_len);
    char *sub = dup_cstr(sub_dir, sub_len);
    char *sname = dup_cstr(sock_name, sock_len);
    if (base == NULL || sub == NULL || sname == NULL || !valid_single_component(sname)) {
        g_free(base);
        g_free(sub);
        g_free(sname);
        copy_err(err_buf, err_cap, "invalid socket path");
        return -EINVAL;
    }
    int dirfd = open_anchored_0700_dir(base, sub, 1, FALSE, err_buf, err_cap);
    if (dirfd < 0) {
        g_free(base);
        g_free(sub);
        g_free(sname);
        return dirfd;
    }

    // Two starts at once must not both see a stale socket. Closing dirfd unlocks.
    while (flock(dirfd, LOCK_EX) < 0) {
        if (errno == EINTR) continue;
        int e = errno;
        close(dirfd);
        g_free(base);
        g_free(sub);
        g_free(sname);
        copy_err(err_buf, err_cap, "cannot lock socket directory");
        return -e;
    }

    char full_path[256];
    int fn = snprintf(full_path, sizeof(full_path), "%s/%s/%s", base, sub, sname);
    g_free(base);
    g_free(sub);
    if (fn <= 0 || (size_t)fn >= sizeof(struct sockaddr_un) - offsetof(struct sockaddr_un, sun_path)) {
        close(dirfd);
        g_free(sname);
        copy_err(err_buf, err_cap, "socket path exceeds sun_path limit");
        return -ENAMETOOLONG;
    }

    struct stat existing;
    if (fstatat(dirfd, sname, &existing, AT_SYMLINK_NOFOLLOW) == 0) {
        if (!S_ISSOCK(existing.st_mode)) {
            close(dirfd);
            g_free(sname);
            copy_err(err_buf, err_cap, "non-socket or symlink at socket path");
            return -EPERM;
        }
        // Probe whether another daemon is actively listening.
        int probe = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
        if (probe >= 0) {
            struct sockaddr_un addr;
            memset(&addr, 0, sizeof(addr));
            addr.sun_family = AF_UNIX;
            memcpy(addr.sun_path, full_path, (size_t)fn + 1);
            if (connect(probe, (struct sockaddr *)&addr, sizeof(addr)) == 0) {
                close(probe);
                close(dirfd);
                g_free(sname);
                copy_err(err_buf, err_cap, "bloody-stoopd is already running");
                return -EADDRINUSE;
            }
            close(probe);
        }
        if (unlinkat(dirfd, sname, 0) < 0 && errno != ENOENT) {
            int e = errno;
            close(dirfd);
            g_free(sname);
            copy_err(err_buf, err_cap, "cannot unlink stale socket");
            return -e;
        }
    }

    int fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (fd < 0) {
        int e = errno;
        close(dirfd);
        g_free(sname);
        copy_err(err_buf, err_cap, "socket() failed");
        return -e;
    }

    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    memcpy(addr.sun_path, full_path, (size_t)fn + 1);

    if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        int e = errno;
        close(fd);
        close(dirfd);
        g_free(sname);
        copy_err(err_buf, err_cap, "bind() failed");
        return -e;
    }
    if (fchmodat(dirfd, sname, 0600, 0) < 0) {
        int e = errno;
        close(fd);
        unlinkat(dirfd, sname, 0);
        close(dirfd);
        g_free(sname);
        copy_err(err_buf, err_cap, "fchmodat(0600) failed");
        return -e;
    }
    struct stat bound_st;
    if (fstatat(dirfd, sname, &bound_st, AT_SYMLINK_NOFOLLOW) < 0 ||
        !S_ISSOCK(bound_st.st_mode) ||
        bound_st.st_uid != getuid() ||
        (bound_st.st_mode & 0777) != 0600) {
        close(fd);
        unlinkat(dirfd, sname, 0);
        close(dirfd);
        g_free(sname);
        copy_err(err_buf, err_cap, "socket post-bind security verification failed");
        return -EPERM;
    }
    if (listen(fd, 16) < 0) {
        int e = errno;
        close(fd);
        unlinkat(dirfd, sname, 0);
        close(dirfd);
        g_free(sname);
        copy_err(err_buf, err_cap, "listen() failed");
        return -e;
    }
    close(dirfd);
    g_free(sname);
    return fd;
}

int32_t bs_unix_connect_anchored(const uint8_t *base_dir,
                                 size_t base_len,
                                 const uint8_t *sub_dir,
                                 size_t sub_len,
                                 const uint8_t *sock_name,
                                 size_t sock_len,
                                 uint8_t *err_buf,
                                 size_t err_cap) {
    char *base = dup_cstr(base_dir, base_len);
    char *sub = dup_cstr(sub_dir, sub_len);
    char *sname = dup_cstr(sock_name, sock_len);
    if (base == NULL || sub == NULL || sname == NULL || !valid_single_component(sname)) {
        g_free(base);
        g_free(sub);
        g_free(sname);
        copy_err(err_buf, err_cap, "invalid socket path");
        return -EINVAL;
    }
    int dirfd = open_anchored_0700_dir(base, sub, 0, FALSE, err_buf, err_cap);
    if (dirfd < 0) {
        g_free(base);
        g_free(sub);
        g_free(sname);
        return dirfd;
    }
    struct stat st;
    if (fstatat(dirfd, sname, &st, AT_SYMLINK_NOFOLLOW) < 0 ||
        !S_ISSOCK(st.st_mode) ||
        st.st_uid != getuid() ||
        (st.st_mode & 0777) != 0600) {
        close(dirfd);
        g_free(base);
        g_free(sub);
        g_free(sname);
        copy_err(err_buf, err_cap, "socket security check failed");
        return -EPERM;
    }
    close(dirfd);

    char full_path[256];
    int fn = snprintf(full_path, sizeof(full_path), "%s/%s/%s", base, sub, sname);
    g_free(base);
    g_free(sub);
    g_free(sname);
    if (fn <= 0 || (size_t)fn >= sizeof(struct sockaddr_un) - offsetof(struct sockaddr_un, sun_path)) {
        copy_err(err_buf, err_cap, "socket path too long");
        return -ENAMETOOLONG;
    }

    int fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (fd < 0) {
        return -errno;
    }
    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    memcpy(addr.sun_path, full_path, (size_t)fn + 1);
    if (connect(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        int e = errno;
        close(fd);
        copy_err(err_buf, err_cap, "connect() failed");
        return -e;
    }
    return fd;
}

int32_t bs_unix_accept_peer(int32_t listen_fd,
                            int32_t timeout_ms,
                            uint32_t *peer_uid_out,
                            uint32_t *peer_gid_out,
                            int32_t *peer_pid_out) {
    if (listen_fd < 0) {
        return -EBADF;
    }
    if (timeout_ms >= 0) {
        int rc = bs_fd_poll_read(listen_fd, timeout_ms);
        if (rc <= 0) {
            return rc == 0 ? -EAGAIN : rc;
        }
    }
    int cfd = accept4(listen_fd, NULL, NULL, SOCK_CLOEXEC);
    if (cfd < 0) {
        return -errno;
    }
    int32_t crc = bs_unix_peer_cred(cfd, peer_uid_out, peer_gid_out, peer_pid_out);
    if (crc < 0) {
        close(cfd);
        return crc;
    }
    return cfd;
}

int32_t bs_spawn_orb_subprocess(const uint8_t *exe_path,
                                size_t exe_len,
                                int32_t *stdin_w_out,
                                int32_t *stdout_r_out,
                                int32_t *pid_out) {
    if (stdin_w_out == NULL || stdout_r_out == NULL || pid_out == NULL) {
        return -EINVAL;
    }
    *stdin_w_out = -1;
    *stdout_r_out = -1;
    *pid_out = -1;

    char *exe = dup_cstr(exe_path, exe_len);
    if (exe == NULL || exe[0] == 0) {
        g_free(exe);
        return -EINVAL;
    }

    int in_pipe[2] = {-1, -1};
    int out_pipe[2] = {-1, -1};
    if (pipe2(in_pipe, O_CLOEXEC) < 0) {
        int e = errno;
        g_free(exe);
        return -e;
    }
    if (pipe2(out_pipe, O_CLOEXEC) < 0) {
        int e = errno;
        close(in_pipe[0]);
        close(in_pipe[1]);
        g_free(exe);
        return -e;
    }

    // GLib and PipeWire may have helper threads. Keep allocation and all
    // environment processing in the parent and pass only X11 settings and where its place is kept.
    char **env = g_new0(char *, 1);
    const char *names[] = { "HOME", "XDG_STATE_HOME", "DISPLAY", "XAUTHORITY", "LANG", "LC_ALL" };
    for (size_t i = 0; i < G_N_ELEMENTS(names); ++i) {
        const char *value = g_getenv(names[i]);
        if (value) env = g_environ_setenv(env, names[i], value, TRUE);
    }
    pid_t pid;
    char *argv[] = {exe, "orb", NULL};
    posix_spawn_file_actions_t actions;
    int e = posix_spawn_file_actions_init(&actions);
    if (!e) {
        e = posix_spawn_file_actions_adddup2(&actions, in_pipe[0], STDIN_FILENO);
        if (!e) e = posix_spawn_file_actions_adddup2(&actions, out_pipe[1], STDOUT_FILENO);
        if (!e) e = posix_spawn(&pid, exe, &actions, NULL, argv, env);
        posix_spawn_file_actions_destroy(&actions);
    }
    g_strfreev(env);
    if (e) {
        close(in_pipe[0]);
        close(in_pipe[1]);
        close(out_pipe[0]);
        close(out_pipe[1]);
        g_free(exe);
        return -e;
    }
    g_free(exe);
    close(in_pipe[0]);
    close(out_pipe[1]);
    *stdin_w_out = in_pipe[1];
    *stdout_r_out = out_pipe[0];
    *pid_out = (int32_t)pid;
    return 0;
}

int32_t bs_reap_child(int32_t pid, int32_t send_term) {
    if (pid <= 0) {
        return 0;
    }
    if (send_term != 0) {
        (void)kill((pid_t)pid, SIGTERM);
    }
    int status = 0;
    pid_t rc;
    for (int i = 0; ; ++i) {
        rc = waitpid((pid_t)pid, &status, WNOHANG);
        if (rc < 0 && errno == EINTR) continue;
        if (rc != 0 || !send_term) break;
        if (i >= 20) {
            (void)kill((pid_t)pid, SIGKILL);
            do { rc = waitpid((pid_t)pid, &status, 0); } while (rc < 0 && errno == EINTR);
            break;
        }
        bs_sleep_ms(2);
    }
    if (rc < 0) {
        return -errno;
    }
    return rc > 0 ? 1 : 0;
}
