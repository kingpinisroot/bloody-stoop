#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <fcntl.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include "transcribe.h"
#include "transcribe/vad.h"

/* Persistent Gate-8b shim tests (fix-loop round 3): synthetic native
 * double plus the REAL shim. Builds/runs via ../tools/run-shim-tests.sh.
 * Covers atomic run+copy, free-during-run, OOM/native errors, VAD
 * protocol errors, init-once/failure, and the FD-bound verified load
 * (hash mismatch, trailing bytes, path-swap, load counter). The old
 * path-based bst_load_model must NOT exist in the shim any more. */
struct transcribe_model { int unused; };
struct transcribe_session { char text[32]; };
struct transcribe_vad_session {
    float probs[8];
    int n_probs;
    int null_probs;
    int nonfinite;
    int64_t first_frame;
    int feed_count;
};

static atomic_int fake_init_status = 0;
static atomic_int fake_init_calls = 0;
static atomic_int fake_native_run_calls = 0;
static atomic_int fake_no_mmap = 0;
static atomic_int fake_loaded_first_byte = 0;
static int fake_run_status = 0;
static int fake_feed_status = 0;
static int fake_get_result_status = 0;
static int fake_vad_n_probs = 0;
static int fake_vad_null_probs = 0;
static int fake_vad_nonfinite = 0;
static int64_t fake_vad_first_frame = 0;
static int fake_lag_vad = 0;

static pthread_mutex_t fake_run_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t fake_run_cond = PTHREAD_COND_INITIALIZER;
static int fake_block_run = 0;
static int fake_run_entered = 0;
static int fake_run_release = 0;

static atomic_int fail_malloc = 0;
void *__real_malloc(size_t size);
void __real_free(void *ptr);
void *__wrap_malloc(size_t size) {
    if (atomic_load(&fail_malloc)) return NULL;
    return __real_malloc(size);
}
void __wrap_free(void *ptr) { __real_free(ptr); }

void transcribe_log_set(transcribe_log_callback cb, void *userdata) {
    (void)cb; (void)userdata;
}
const char *transcribe_version(void) { return "0.6.0"; }
const char *transcribe_status_string(int code) { (void)code; return "synthetic status"; }
transcribe_status transcribe_init_backends_default(void) {
    atomic_fetch_add(&fake_init_calls, 1);
    return (transcribe_status)atomic_load(&fake_init_status);
}
size_t transcribe_abi_struct_size(transcribe_abi_struct which) {
    switch (which) {
        case TRANSCRIBE_ABI_MODEL_LOAD_PARAMS: return sizeof(struct transcribe_model_load_params);
        case TRANSCRIBE_ABI_SESSION_PARAMS: return sizeof(struct transcribe_session_params);
        case TRANSCRIBE_ABI_RUN_PARAMS: return sizeof(struct transcribe_run_params);
        case TRANSCRIBE_ABI_VAD_INFO: return sizeof(struct transcribe_vad_info);
        case TRANSCRIBE_ABI_VAD_SESSION_PARAMS: return sizeof(struct transcribe_vad_session_params);
        case TRANSCRIBE_ABI_VAD_RESULT: return sizeof(struct transcribe_vad_result);
        default: return 0;
    }
}
void transcribe_model_load_params_init(struct transcribe_model_load_params *p) {
    memset(p, 0, sizeof(*p)); p->struct_size = sizeof(*p);
}
void transcribe_session_params_init(struct transcribe_session_params *p) {
    memset(p, 0, sizeof(*p)); p->struct_size = sizeof(*p);
}
void transcribe_run_params_init(struct transcribe_run_params *p) {
    memset(p, 0, sizeof(*p)); p->struct_size = sizeof(*p);
}
void transcribe_vad_result_init(struct transcribe_vad_result *p) {
    memset(p, 0, sizeof(*p)); p->struct_size = sizeof(*p);
}
size_t transcribe_abi_struct_align(transcribe_abi_struct which) {
    switch (which) {
        case TRANSCRIBE_ABI_MODEL_LOAD_PARAMS: return _Alignof(struct transcribe_model_load_params);
        case TRANSCRIBE_ABI_SESSION_PARAMS: return _Alignof(struct transcribe_session_params);
        case TRANSCRIBE_ABI_RUN_PARAMS: return _Alignof(struct transcribe_run_params);
        case TRANSCRIBE_ABI_VAD_INFO: return _Alignof(struct transcribe_vad_info);
        case TRANSCRIBE_ABI_VAD_SESSION_PARAMS: return _Alignof(struct transcribe_vad_session_params);
        case TRANSCRIBE_ABI_VAD_RESULT: return _Alignof(struct transcribe_vad_result);
        default: return 0;
    }
}
transcribe_status transcribe_model_load_file(const char *path, const struct transcribe_model_load_params *p, struct transcribe_model **out) {
    FILE *f = fopen(path, "rb");
    if (f) { int c = fgetc(f); atomic_store(&fake_loaded_first_byte, c); fclose(f); }
    atomic_store(&fake_no_mmap, p && p->no_mmap ? 1 : 0);
    *out = (struct transcribe_model *)calloc(1, sizeof(**out));
    return *out ? TRANSCRIBE_OK : TRANSCRIBE_ERR_OOM;
}
void transcribe_model_free(struct transcribe_model *m) { free(m); }
transcribe_status transcribe_session_init(struct transcribe_model *m, const struct transcribe_session_params *p, struct transcribe_session **out) {
    (void)m; (void)p;
    struct transcribe_session *s = (struct transcribe_session *)calloc(1, sizeof(*s));
    if (!s) return TRANSCRIBE_ERR_OOM;
    *out = s;
    return TRANSCRIBE_OK;
}
void transcribe_session_free(struct transcribe_session *s) { free(s); }
transcribe_status transcribe_run(struct transcribe_session *s, const float *pcm, int n, const struct transcribe_run_params *p) {
    (void)p;
    atomic_fetch_add(&fake_native_run_calls, 1);
    pthread_mutex_lock(&fake_run_lock);
    if (fake_block_run) {
        fake_run_entered = 1;
        pthread_cond_broadcast(&fake_run_cond);
        while (!fake_run_release) pthread_cond_wait(&fake_run_cond, &fake_run_lock);
    }
    pthread_mutex_unlock(&fake_run_lock);
    if (fake_run_status) return (transcribe_status)fake_run_status;
    snprintf(s->text, sizeof(s->text), "%c", n > 0 ? (char)pcm[0] : '?');
    return TRANSCRIBE_OK;
}
/* Optional long-transcript mode (race stress widens the unlocked
 * read window in bst_text_len/bst_text_copy). */
#define RACE_TEXT_LEN 4096
static char fake_long_buf[RACE_TEXT_LEN + 1];
static atomic_int fake_long_text = 0;
const char *transcribe_full_text(const struct transcribe_session *s) {
    if (atomic_load(&fake_long_text)) return fake_long_buf;
    return s->text;
}
transcribe_status transcribe_vad_session_init(struct transcribe_model *m, const struct transcribe_vad_session_params *p, struct transcribe_vad_session **out) {
    (void)m; (void)p;
    *out = (struct transcribe_vad_session *)calloc(1, sizeof(**out));
    return *out ? TRANSCRIBE_OK : TRANSCRIBE_ERR_OOM;
}
void transcribe_vad_session_free(struct transcribe_vad_session *v) { free(v); }
transcribe_status transcribe_vad_stream_feed(struct transcribe_vad_session *v, const float *pcm, int n) {
    (void)pcm; (void)n;
    if (fake_feed_status) return (transcribe_status)fake_feed_status;
    v->feed_count += 1;
    if (fake_lag_vad) {
        /* lookahead lag of 2 frames: feeds 1-2 judge nothing, feed k>=3
         * judges frame k-3 as one probability */
        if (v->feed_count <= 2) {
            v->n_probs = 0;
            v->first_frame = v->feed_count;
        } else {
            v->n_probs = 1;
            v->first_frame = v->feed_count - 3;
            v->probs[0] = 0.1f * (float)(v->first_frame + 1);
        }
        v->null_probs = 0;
        v->nonfinite = 0;
        return TRANSCRIBE_OK;
    }
    v->n_probs = fake_vad_n_probs;
    v->null_probs = fake_vad_null_probs;
    v->nonfinite = fake_vad_nonfinite;
    v->first_frame = fake_vad_first_frame;
    for (int i = 0; i < v->n_probs && i < 8; i++) v->probs[i] = 0.1f * (float)(i + 1);
    if (v->nonfinite && v->n_probs > 0) v->probs[v->n_probs - 1] = NAN;
    return TRANSCRIBE_OK;
}
transcribe_status transcribe_vad_get_result(const struct transcribe_vad_session *v, struct transcribe_vad_result *out) {
    if (fake_get_result_status) return (transcribe_status)fake_get_result_status;
    out->n_probs = v->n_probs;
    out->first_frame = v->first_frame;
    out->n_segments = 0;
    return TRANSCRIBE_OK;
}
const float *transcribe_vad_probs(const struct transcribe_vad_session *v) {
    return (v->n_probs == 0 || v->null_probs) ? NULL : v->probs;
}
transcribe_status transcribe_vad_stream_flush(struct transcribe_vad_session *v) {
    v->n_probs = fake_lag_vad ? (v->feed_count < 2 ? v->feed_count : 2) : 0;
    v->first_frame = v->feed_count - v->n_probs;
    for (int i = 0; i < v->n_probs; i++) {
        v->probs[i] = 0.1f * (float)(v->first_frame + i + 1);
    }
    v->feed_count = 0;
    return TRANSCRIBE_OK;
}
void transcribe_vad_stream_reset(struct transcribe_vad_session *v) { (void)v; }

int bst_init_backends(void);
const char *bst_version(void);
int bst_load_model_fd(int, const char *, uint64_t *);
uint64_t bst_load_count(void);
int bst_model_free(uint64_t);
int bst_session_init(uint64_t, int, uint64_t *);
int bst_session_free(uint64_t);
int bst_run_text(uint64_t, const float *, size_t, int, uint64_t *);
int bst_text_len(uint64_t, uint64_t *);
int bst_text_copy(uint64_t, unsigned char *, size_t, uint64_t *);
int bst_release_text(uint64_t);
int bst_vad_session_init(uint64_t, uint64_t *);
int bst_vad_session_free(uint64_t);
int bst_vad_feed_batch(uint64_t, const float *, size_t, int64_t *, float *, size_t, int *);
int bst_vad_flush_batch(uint64_t, int64_t *, float *, size_t, int *);
int bst_vad_reset(uint64_t);
uint64_t bst_abi_size(int);
uint64_t bst_abi_align(int);

static int failures = 0;
static void check(int condition, const char *name) {
    printf("%s: %s\n", condition ? "PASS" : "FAIL", name);
    if (!condition) failures += 1;
}
/* Collect a snapshot handle's text into a caller buffer (the only
 * way transcript bytes cross the FFI now) and report the status. */
static int collect_text(uint64_t handle, char *buf, size_t cap) {
    uint64_t len = 0;
    int st = bst_text_len(handle, &len);
    if (st != 0) return st;
    if (len + 1u > (uint64_t)cap) return -105;
    uint64_t out = 0;
    return bst_text_copy(handle, (unsigned char *)buf, cap, &out);
}
static void short_sleep(void) {
    struct timespec ts = {0, 100000000L};
    nanosleep(&ts, NULL);
}
static void reset_fake_run(int block) {
    pthread_mutex_lock(&fake_run_lock);
    fake_block_run = block;
    fake_run_entered = 0;
    fake_run_release = 0;
    pthread_mutex_unlock(&fake_run_lock);
    atomic_store(&fake_native_run_calls, 0);
}
static void wait_fake_run_entered(void) {
    pthread_mutex_lock(&fake_run_lock);
    while (!fake_run_entered) pthread_cond_wait(&fake_run_cond, &fake_run_lock);
    pthread_mutex_unlock(&fake_run_lock);
}
static void release_fake_run(void) {
    pthread_mutex_lock(&fake_run_lock);
    fake_run_release = 1;
    pthread_cond_broadcast(&fake_run_cond);
    pthread_mutex_unlock(&fake_run_lock);
}
static const char SHA_ABC[] = "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";

/* --- Secure test temp directory (round 6) -------------------------------
 * Every temp file this suite creates lives inside ONE private directory
 * created with mkdtemp (mode 0700, unpredictable name). The runner passes
 * its own 0700 mktemp -d WORK dir via BST_TEST_TMPDIR; standalone runs fall
 * back to $TMPDIR or /tmp and still get a private mkdtemp subdir. No test
 * writes to a predictable world-writable path any more. */
static char test_tmpdir[4096];

static void test_temp_rm_rf(const char *path) {
    DIR *d = opendir(path);
    if (!d) { (void)unlink(path); return; }
    struct dirent *de;
    while ((de = readdir(d)) != NULL) {
        if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) continue;
        char child[4200];
        int n = snprintf(child, sizeof child, "%s/%s", path, de->d_name);
        if (n <= 0 || (size_t)n >= sizeof child) continue;
        struct stat st;
        if (lstat(child, &st) == 0 && S_ISDIR(st.st_mode)) {
            test_temp_rm_rf(child);
        } else {
            (void)unlink(child);
        }
    }
    closedir(d);
    (void)rmdir(path);
}

static void test_temp_atexit(void) {
    if (test_tmpdir[0]) test_temp_rm_rf(test_tmpdir);
}

/* Creates the private 0700 dir. Returns 0 on success. */
static int test_temp_init(void) {
    const char *base = getenv("BST_TEST_TMPDIR");
    if (!base || !*base) base = getenv("TMPDIR");
    if (!base || !*base) base = "/tmp";
    int n = snprintf(test_tmpdir, sizeof test_tmpdir, "%s/bst-shim-XXXXXX", base);
    if (n <= 0 || (size_t)n >= sizeof test_tmpdir) return -1;
    if (!mkdtemp(test_tmpdir)) return -1;
    struct stat st;
    if (stat(test_tmpdir, &st) != 0) return -1;
    if ((st.st_mode & 0777) != 0700) return -1;
    atexit(test_temp_atexit);
    return 0;
}

/* Fills buf with "<private dir>/<tag>-XXXXXX" for mkstemp. */
static void test_tmp_template(char *buf, size_t cap, const char *tag) {
    snprintf(buf, cap, "%s/%s-XXXXXX", test_tmpdir, tag);
}

static int write_tmp_file(char *tmpl, const char *content) {
    int fd = mkstemp(tmpl);
    if (fd < 0) return -1;
    /* mkstemp creates 0600; tighten defensively against umask surprises. */
    if (fchmod(fd, 0600) != 0) { close(fd); unlink(tmpl); return -1; }
    size_t len = strlen(content);
    if (write(fd, content, len) != (ssize_t)len) { close(fd); return -1; }
    if (lseek(fd, 0, SEEK_SET) < 0) { close(fd); return -1; }
    return fd;
}
static int make_model_fd(const char *content, const char *model_id, uint64_t *m) {
    (void)content;
    char tmpl[4200];
    test_tmp_template(tmpl, sizeof tmpl, "model");
    int fd = write_tmp_file(tmpl, content);
    if (fd < 0) return 1;
    int st = bst_load_model_fd(fd, model_id, m);
    close(fd);
    unlink(tmpl);
    return st;
}
static int make_stt(uint64_t *m, uint64_t *s) {
    if (make_model_fd("abc", "vad", m) != 0) return 1;
    if (bst_session_init(*m, 2, s) != 0) return 2;
    return 0;
}
static void test_fd_verified_load(void) {
    uint64_t before = bst_load_count();
    uint64_t m = 0;
    /* caller-selected hash no longer exists as an API: unknown id and
     * wrong content against the compiled catalog both fail closed */
    int st = make_model_fd("abc", "no-such-model", &m);
    check(st == -108 && bst_load_count() == before, "fd/unknown catalog id rejected, counter unchanged");
    st = make_model_fd("xyz", "vad", &m);
    check(st == -107 && bst_load_count() == before, "fd/content mismatch vs catalog rejected");
    st = make_model_fd("abcX", "vad", &m);
    check(st == -107 && bst_load_count() == before, "fd/trailing bytes rejected");
    /* short heap id must not read out of bounds (ASan regression) */
    {
        char *short_id = strdup("aa");
        char tmpl[4200];
        test_tmp_template(tmpl, sizeof tmpl, "short");
        int fd = write_tmp_file(tmpl, "abc");
        uint64_t sm = 0;
        int sst = (fd >= 0 && short_id) ? bst_load_model_fd(fd, short_id, &sm) : -999;
        check(sst == -108, "fd/short heap id rejected without OOB read");
        free(short_id);
        if (fd >= 0) { close(fd); unlink(tmpl); }
    }
    /* path swap after open: fd inode is what gets verified+loaded */
    char tmpl[4200];
    test_tmp_template(tmpl, sizeof tmpl, "swap");
    int fd = write_tmp_file(tmpl, "abc");
    check(fd >= 0, "fd/swap setup");
    char repl[4200];
    test_tmp_template(repl, sizeof repl, "swap-repl");
    int rfd = write_tmp_file(repl, "xyz");
    check(rfd >= 0 && rename(repl, tmpl) == 0, "fd/swap path replaced after open");
    close(rfd);
    uint64_t sm = 0;
    st = bst_load_model_fd(fd, "vad", &sm);
    check(st == 0 && atomic_load(&fake_loaded_first_byte) == 'a' && bst_load_count() == before + 1,
          "fd/swapped path still loads verified inode");
    close(fd);
    unlink(tmpl);
    check(bst_model_free(sm) == 0, "fd/cleanup");
    /* forged text handles are rejected, never freed */
    check(bst_release_text(0xdeadbeefULL) == -102, "text/bogus handle release rejected");
    check(bst_release_text(0) == -102, "text/null handle release rejected");
    uint64_t blen = 77;
    check(bst_text_len(0xdeadbeefULL, &blen) == -102 && blen == 0, "text/bogus handle len rejected");
}

struct mutate_ctx { int fd; _Atomic int stop; _Atomic int write_failed; };
static void *mutate_writer(void *arg) {
    struct mutate_ctx *c = (struct mutate_ctx *)arg;
    int flip = 0;
    while (!atomic_load(&c->stop)) {
        if (pwrite(c->fd, flip ? "abc" : "xyz", 3, 0) != 3) {
            atomic_store(&c->write_failed, 1);
            break;
        }
        flip = !flip;
    }
    return NULL;
}
static void test_mutate_during_load(void) {
    /* Invariant under concurrent mutation of the source fd: a load
     * either fails (-107) or loads the catalog-authenticated content
     * ('a') - it must NEVER successfully load mutated bytes ('x'). */
    char tmpl[4200];
    test_tmp_template(tmpl, sizeof tmpl, "mutate");
    int fd = write_tmp_file(tmpl, "abc");
    check(fd >= 0, "mutate/setup");
    struct mutate_ctx ctx;
    ctx.fd = fd;
    atomic_init(&ctx.stop, 0);
    atomic_init(&ctx.write_failed, 0);
    pthread_t th;
    check(pthread_create(&th, NULL, mutate_writer, &ctx) == 0, "mutate/writer started");
    int violated = 0;
    int successes = 0;
    for (int i = 0; i < 200 && !violated; i++) {
        uint64_t m = 0;
        atomic_store(&fake_loaded_first_byte, 0);
        int st = bst_load_model_fd(fd, "vad", &m);
        if (st == 0) {
            successes++;
            if (atomic_load(&fake_loaded_first_byte) != 'a') violated = 1;
            bst_model_free(m);
        } else if (st != -107) {
            violated = 1;
        }
    }
    atomic_store(&ctx.stop, 1);
    pthread_join(th, NULL);
    check(!atomic_load(&ctx.write_failed), "mutate/writer pwrite results checked");
    close(fd);
    unlink(tmpl);
    check(!violated && successes > 0, "mutate/never loads mutated content (sealed memfd)");
}

struct run_ctx {
    uint64_t session;
    char tag;
    int status;
    char text[32];
    atomic_int started;
};
static void *run_text_thread(void *arg) {
    struct run_ctx *c = (struct run_ctx *)arg;
    float pcm[512] = {0};
    pcm[0] = (float)c->tag;
    atomic_store(&c->started, 1);
    uint64_t handle = 0;
    c->status = bst_run_text(c->session, pcm, 512, 0, &handle);
    if (c->status == 0 && handle != 0) {
        char buf[32] = {0};
        int cst = collect_text(handle, buf, sizeof(buf));
        snprintf(c->text, sizeof(c->text), "%s", cst == 0 ? buf : "(collect-failed)");
        bst_release_text(handle);
    } else {
        snprintf(c->text, sizeof(c->text), "(no-handle)");
    }
    return NULL;
}
static void init_run_ctx(struct run_ctx *c, uint64_t session, char tag) {
    memset(c, 0, sizeof(*c));
    c->session = session;
    c->tag = tag;
    c->status = -999;
    atomic_init(&c->started, 0);
}

static void test_atomic_run_copy(void) {
    uint64_t m = 0, s = 0;
    check(make_stt(&m, &s) == 0 && atomic_load(&fake_no_mmap) == 1, "setup/no_mmap");
    reset_fake_run(1);
    struct run_ctx first, second;
    init_run_ctx(&first, s, 'A');
    init_run_ctx(&second, s, 'B');
    pthread_t t1, t2;
    pthread_create(&t1, NULL, run_text_thread, &first);
    wait_fake_run_entered();
    pthread_create(&t2, NULL, run_text_thread, &second);
    while (!atomic_load(&second.started)) sched_yield();
    short_sleep();
    int native_before_release = atomic_load(&fake_native_run_calls);
    release_fake_run();
    pthread_join(t1, NULL);
    pthread_join(t2, NULL);
    check(native_before_release == 1, "atomic/second run waited for compute lock");
    check(first.status == 0 && second.status == 0 && strcmp(first.text, "A") == 0 && strcmp(second.text, "B") == 0,
          "atomic/each caller receives its own run text");
    check(bst_session_free(s) == 0 && bst_model_free(m) == 0, "atomic/cleanup");
}

struct free_ctx {
    uint64_t model;
    uint64_t session;
    int session_status;
    int model_status;
    atomic_int done;
};
static void *free_thread(void *arg) {
    struct free_ctx *c = (struct free_ctx *)arg;
    c->session_status = bst_session_free(c->session);
    c->model_status = bst_model_free(c->model);
    atomic_store(&c->done, 1);
    return NULL;
}
static void test_free_during_run(void) {
    uint64_t m = 0, s = 0;
    check(make_stt(&m, &s) == 0, "free/setup");
    reset_fake_run(1);
    struct run_ctx run;
    init_run_ctx(&run, s, 'A');
    struct free_ctx fr;
    memset(&fr, 0, sizeof(fr));
    fr.model = m; fr.session = s;
    fr.session_status = -999; fr.model_status = -999;
    atomic_init(&fr.done, 0);
    pthread_t rt, ft;
    pthread_create(&rt, NULL, run_text_thread, &run);
    wait_fake_run_entered();
    pthread_create(&ft, NULL, free_thread, &fr);
    short_sleep();
    int done_before_release = atomic_load(&fr.done);
    release_fake_run();
    pthread_join(rt, NULL);
    pthread_join(ft, NULL);
    check(done_before_release == 0, "free/lifecycle waited for in-flight run");
    check(run.status == 0 && strcmp(run.text, "A") == 0 && fr.session_status == 0 && fr.model_status == 0 && atomic_load(&fr.done) == 1,
          "free/run copy remains valid and lifecycle then succeeds");
    float pcm[512] = {0};
    uint64_t stale_handle = 12345;
    int stale_status = bst_run_text(s, pcm, 512, 0, &stale_handle);
    check(stale_status == -102 && stale_handle == 0, "free/stale handle fails closed");
}

static void test_oom_and_native_error(void) {
    uint64_t m = 0, s = 0;
    check(make_stt(&m, &s) == 0, "oom/setup");
    reset_fake_run(0);
    float pcm[512] = {0}; pcm[0] = (float)'A';
    uint64_t handle = 999;
    atomic_store(&fail_malloc, 1);
    int status = bst_run_text(s, pcm, 512, 0, &handle);
    atomic_store(&fail_malloc, 0);
    check(status == -104 && handle == 0, "oom/transcript copy allocation failure is visible");
    status = bst_run_text(s, pcm, 512, 0, &handle);
    char buf[32] = {0};
    int cst = (status == 0 && handle != 0) ? collect_text(handle, buf, sizeof(buf)) : -999;
    check(status == 0 && cst == 0 && strcmp(buf, "A") == 0, "oom/next run succeeds with owned snapshot");
    check(handle != 0 && bst_release_text(handle) == 0, "oom/release succeeds");
    handle = 999;
    fake_run_status = 14;
    status = bst_run_text(s, pcm, 512, 0, &handle);
    fake_run_status = 0;
    check(status == 14 && handle == 0, "oom/native error never yields a stale handle as success");
    check(bst_session_free(s) == 0 && bst_model_free(m) == 0, "oom/cleanup");
}

static void test_vad_errors(void) {
    uint64_t m = 0, v = 0;
    check(make_model_fd("abc", "vad", &m) == 0 && bst_vad_session_init(m, &v) == 0, "vad/setup");
    float pcm[512] = {0};
    float probs[16];
    int64_t first = -1;
    int n = -1;
    fake_vad_n_probs = 3; fake_vad_first_frame = 7;
    int st = bst_vad_feed_batch(v, pcm, 512, &first, probs, 16, &n);
    check(st == 0 && n == 3 && first == 7 && fabsf(probs[2] - 0.3f) < 0.0001f, "vad/batch probs and first frame");
    fake_get_result_status = 14;
    st = bst_vad_feed_batch(v, pcm, 512, &first, probs, 16, &n);
    check(st == 14 && n == 0, "vad/get_result error propagated");
    fake_get_result_status = 0; fake_feed_status = 8;
    st = bst_vad_feed_batch(v, pcm, 512, &first, probs, 16, &n);
    check(st == 8 && n == 0, "vad/feed error propagated");
    fake_feed_status = 0; fake_vad_null_probs = 1;
    st = bst_vad_feed_batch(v, pcm, 512, &first, probs, 16, &n);
    check(st == -105 && n == 0, "vad/null probability array is protocol error");
    fake_vad_null_probs = 0; fake_vad_nonfinite = 1;
    st = bst_vad_feed_batch(v, pcm, 512, &first, probs, 16, &n);
    check(st == -105 && n == 0, "vad/non-finite probability is protocol error");
    fake_vad_nonfinite = 0; fake_vad_n_probs = 0;
    st = bst_vad_feed_batch(v, pcm, 512, &first, probs, 16, &n);
    check(st == 0 && n == 0, "vad/zero probs on complete frame is legal lookahead (not error)");
    st = bst_vad_feed_batch(v, pcm, 256, &first, probs, 16, &n);
    check(st == 0 && n == 0, "vad/partial C frame remains not-judged-yet");
    check(bst_vad_feed_batch(v, pcm, 512, &first, NULL, 16, &n) == -102, "vad/null probs buffer rejected");
    check(bst_vad_feed_batch(v, pcm, 512, &first, probs, 16, NULL) == -102, "vad/null out_n rejected");
    check(bst_vad_feed_batch(0, pcm, 512, &first, probs, 16, &n) == -102, "vad/null handle rejected");
    fake_vad_n_probs = 3; fake_vad_first_frame = 7;
    st = bst_vad_feed_batch(v, pcm, 512, &first, probs, 2, &n);
    check(st == -105 && n == 0, "vad/prob backlog beyond caller cap is protocol error");
    fake_vad_n_probs = 0;
    check(bst_vad_session_free(v) == 0 && bst_model_free(m) == 0, "vad/cleanup");
}

/* Persistent regression for the round-5 text-ABA finding: a stale
 * handle released after its slot was reused must fail (-102), the
 * live snapshot must stay intact, and a short caller buffer must be
 * a retryable protocol error reporting the needed length. */
static void test_text_aba(void) {
    uint64_t m = 0, s = 0;
    check(make_stt(&m, &s) == 0, "aba/setup");
    float pcm[512] = {0};
    pcm[0] = (float)'A';
    uint64_t h1 = 0;
    check(bst_run_text(s, pcm, 512, 0, &h1) == 0 && h1 != 0, "aba/first run handle");
    char buf[32] = {0};
    check(collect_text(h1, buf, sizeof(buf)) == 0 && strcmp(buf, "A") == 0, "aba/first text is A");
    check(bst_release_text(h1) == 0, "aba/first release");
    pcm[0] = (float)'B';
    uint64_t h2 = 0;
    check(bst_run_text(s, pcm, 512, 0, &h2) == 0 && h2 != 0, "aba/second run handle");
    check(h2 != h1, "aba/generation-tagged handles differ after reuse");
    check(bst_release_text(h1) == -102, "aba/stale release rejected after reuse");
    uint64_t slen = 77;
    check(bst_text_len(h1, &slen) == -102 && slen == 0, "aba/stale len rejected");
    char buf2[32] = {0};
    check(collect_text(h2, buf2, sizeof(buf2)) == 0 && strcmp(buf2, "B") == 0,
          "aba/live snapshot intact after stale release");
    check(bst_release_text(h2) == 0, "aba/rightful release succeeds");
    check(bst_release_text(h2) == -102, "aba/double release rejected");
    pcm[0] = (float)'A';
    uint64_t h3 = 0;
    check(bst_run_text(s, pcm, 512, 0, &h3) == 0 && h3 != 0, "aba/third run handle");
    unsigned char tiny[1] = {0};
    uint64_t needed = 0;
    check(bst_text_copy(h3, tiny, 1, &needed) == -105 && needed == 1,
          "aba/short buffer is retryable protocol error with needed length");
    check(bst_release_text(h3) == 0, "aba/third release");
    check(bst_session_free(s) == 0 && bst_model_free(m) == 0, "aba/cleanup");
}

/* Persistent lag-batch regression: a lookahead source judges nothing
 * for the first feeds, then one frame per feed with an advancing
 * first_frame the engine can reassign buffered PCM by. */
static void test_vad_lag_batch(void) {
    uint64_t m = 0, v = 0;
    check(make_model_fd("abc", "vad", &m) == 0 && bst_vad_session_init(m, &v) == 0, "lag/setup");
    float pcm[512] = {0};
    float probs[16];
    int64_t first = -1;
    int n = -1;
    fake_lag_vad = 1;
    int st1 = bst_vad_feed_batch(v, pcm, 512, &first, probs, 16, &n);
    check(st1 == 0 && n == 0, "lag/feed 1 not judged yet (legal)");
    int st2 = bst_vad_feed_batch(v, pcm, 512, &first, probs, 16, &n);
    check(st2 == 0 && n == 0, "lag/feed 2 not judged yet (legal)");
    int st3 = bst_vad_feed_batch(v, pcm, 512, &first, probs, 16, &n);
    check(st3 == 0 && n == 1 && first == 0 && fabsf(probs[0] - 0.1f) < 0.0001f, "lag/feed 3 judges frame 0");
    int st4 = bst_vad_feed_batch(v, pcm, 512, &first, probs, 16, &n);
    check(st4 == 0 && n == 1 && first == 1 && fabsf(probs[0] - 0.2f) < 0.0001f, "lag/feed 4 judges frame 1");
    int st5 = bst_vad_flush_batch(v, &first, probs, 16, &n);
    check(st5 == 0 && n == 2 && first == 2 &&
          fabsf(probs[0] - 0.3f) < 0.0001f && fabsf(probs[1] - 0.4f) < 0.0001f,
          "lag/flush judges frames 2 and 3 in order");
    check(bst_vad_flush_batch(v, &first, probs, 16, &n) == 0 && n == 0,
          "lag/second flush empty");
    for (int i = 0; i < 3; i++)
        check(bst_vad_feed_batch(v, pcm, 512, &first, probs, 16, &n) == 0,
              "lag/next stream feed");
    check(n == 1 && first == 0, "lag/next stream starts at index 0");
    fake_lag_vad = 0;
    check(bst_vad_session_free(v) == 0 && bst_model_free(m) == 0, "lag/cleanup");
}

/* Round 6: non-finite input PCM must be rejected at the shim boundary,
 * before any native call, for BOTH run and VAD feed. The native contract
 * already forbids NaN/Inf; the shim must enforce it deterministically. */
static void test_pcm_finite_validation(void) {
    uint64_t m = 0, s = 0, v = 0;
    check(make_stt(&m, &s) == 0, "finite/setup stt");
    check(bst_vad_session_init(m, &v) == 0, "finite/setup vad");
    reset_fake_run(0);

    float pcm[512] = {0};
    pcm[10] = NAN;
    uint64_t h = 777;
    int st = bst_run_text(s, pcm, 512, 0, &h);
    check(st == -102 && h == 0, "finite/run NaN rejected with -102 and no handle");
    check(atomic_load(&fake_native_run_calls) == 0, "finite/run NaN never reaches native");

    pcm[10] = INFINITY;
    h = 777;
    st = bst_run_text(s, pcm, 512, 0, &h);
    check(st == -102 && h == 0, "finite/run +Inf rejected");

    pcm[10] = -INFINITY;
    h = 777;
    st = bst_run_text(s, pcm, 512, 0, &h);
    check(st == -102 && h == 0, "finite/run -Inf rejected");

    /* A rejected call leaves the session usable: a finite run succeeds. */
    pcm[10] = 0.0f; pcm[0] = (float)'F';
    h = 0;
    st = bst_run_text(s, pcm, 512, 0, &h);
    char good[32] = {0};
    int gc = (st == 0 && h != 0) ? collect_text(h, good, sizeof good) : -99;
    check(st == 0 && gc == 0 && strcmp(good, "F") == 0, "finite/session still usable after rejection");
    if (h) bst_release_text(h);

    int64_t first = -1;
    float probs[16];
    int n = -1;
    float vf[512] = {0};
    vf[3] = NAN;
    st = bst_vad_feed_batch(v, vf, 512, &first, probs, 16, &n);
    check(st == -102 && n == 0, "finite/vad NaN frame rejected with -102");
    vf[3] = INFINITY;
    st = bst_vad_feed_batch(v, vf, 512, &first, probs, 16, &n);
    check(st == -102 && n == 0, "finite/vad +Inf frame rejected");
    /* Valid frame afterwards still works (stream left untouched). */
    vf[3] = 0.0f;
    fake_vad_n_probs = 1; fake_vad_first_frame = 0;
    st = bst_vad_feed_batch(v, vf, 512, &first, probs, 16, &n);
    check(st == 0 && n == 1, "finite/vad valid frame after rejection works");
    fake_vad_n_probs = 0;

    check(bst_vad_session_free(v) == 0, "finite/vad cleanup");
    check(bst_session_free(s) == 0 && bst_model_free(m) == 0, "finite/cleanup");
}

/* Round 6: bst_text_len/bst_text_copy must not dereference the snapshot
 * outside the registry lock. A release racing a read must produce either a
 * complete correct copy or a clean -102, never a UAF/garbled read. Under
 * ASan the pre-fix unlocked strlen/memcpy vs release free is reported as a
 * heap-use-after-free. */
struct race_round {
    uint64_t handle;
    atomic_int stop;
    atomic_int corrupt;
    atomic_int badstatus;
};
static void *race_reader(void *arg) {
    struct race_round *r = (struct race_round *)arg;
    char buf[RACE_TEXT_LEN + 64];
    while (!atomic_load(&r->stop)) {
        uint64_t len = 0;
        int lst = bst_text_len(r->handle, &len);
        if (lst == -102) continue; /* released between rounds */
        if (lst != 0) { atomic_store(&r->badstatus, lst); break; }
        uint64_t out = 0;
        int cst = bst_text_copy(r->handle, (unsigned char *)buf, sizeof buf, &out);
        if (cst == -102) continue;
        if (cst != 0) { atomic_store(&r->badstatus, cst); break; }
        if (out != RACE_TEXT_LEN ||
            memcmp(buf, fake_long_buf, RACE_TEXT_LEN) != 0) {
            atomic_store(&r->corrupt, 1);
        }
    }
    return NULL;
}
static void test_text_release_race(void) {
    uint64_t m = 0, s = 0;
    check(make_stt(&m, &s) == 0, "race/setup");
    memset(fake_long_buf, 'R', RACE_TEXT_LEN);
    fake_long_buf[RACE_TEXT_LEN] = '\0';
    atomic_store(&fake_long_text, 1);

    int rounds_bad = 0;
    const int ROUNDS = 120;
    const int READERS = 6;
    for (int round = 0; round < ROUNDS; round++) {
        float pcm[512] = {0};
        pcm[0] = (float)'A';
        uint64_t h = 0;
        int st = bst_run_text(s, pcm, 512, 0, &h);
        if (st != 0 || h == 0) { rounds_bad++; break; }
        struct race_round rr;
        rr.handle = h;
        atomic_init(&rr.stop, 0);
        atomic_init(&rr.corrupt, 0);
        atomic_init(&rr.badstatus, 0);
        pthread_t th[READERS];
        for (int i = 0; i < READERS; i++) pthread_create(&th[i], NULL, race_reader, &rr);
        struct timespec wait = {0, 2000000L}; /* 2 ms of concurrent reads */
        nanosleep(&wait, NULL);
        int rst = bst_release_text(h); /* races the readers' unlocked copy */
        atomic_store(&rr.stop, 1);
        for (int i = 0; i < READERS; i++) pthread_join(th[i], NULL);
        if (rst != 0 || atomic_load(&rr.corrupt) || atomic_load(&rr.badstatus)) {
            rounds_bad++;
        }
    }
    atomic_store(&fake_long_text, 0);
    check(rounds_bad == 0, "race/len+copy vs release: no UAF, corruption or bad status");
    check(bst_session_free(s) == 0 && bst_model_free(m) == 0, "race/cleanup");
}

int main(int argc, char **argv) {
    if (test_temp_init() != 0) {
        fprintf(stderr, "FATAL: secure test temp dir setup failed\n");
        return 2;
    }
    check((test_tmpdir[0] != 0), "temp/private 0700 directory initialized");
    if (argc > 1 && strcmp(argv[1], "init-fail") == 0) {
        atomic_store(&fake_init_status, 8);
        int first = bst_init_backends();
        int second = bst_init_backends();
        int calls = atomic_load(&fake_init_calls);
        uint64_t abi0 = bst_abi_size(0), abi2 = bst_abi_size(2);
        printf("INIT_FAIL: first=%d second=%d calls=%d abi0=%llu abi2=%llu version=%s\n",
               first, second, calls, (unsigned long long)abi0, (unsigned long long)abi2, bst_version());
        check(first == 8 && second == 8 && calls == 1, "init-failure is sticky and initialized once");
        {
            char tmpl[4200];
            test_tmp_template(tmpl, sizeof tmpl, "initfail");
            int fd = write_tmp_file(tmpl, "abc");
            uint64_t m2 = 0;
            int lst = fd >= 0 ? bst_load_model_fd(fd, "vad", &m2) : -999;
            check(lst == 8, "init-failure/load_fd surfaces init status, never proceeds");
            if (fd >= 0) { close(fd); unlink(tmpl); }
        }
        check(abi0 > 0 && abi2 > 0, "init-failure metadata remains separately observable");
        printf("INIT_FAIL_SUMMARY: failures=%d (Blood local_engine_ready must reject init status)\n", failures);
        return failures ? 1 : 0;
    }
    int init = bst_init_backends();
    check(init == 0 && bst_init_backends() == 0 && atomic_load(&fake_init_calls) == 1, "init/once");
    test_fd_verified_load();
    test_mutate_during_load();
    test_atomic_run_copy();
    test_free_during_run();
    test_oom_and_native_error();
    test_vad_errors();
    test_text_aba();
    test_vad_lag_batch();
    test_pcm_finite_validation();
    test_text_release_race();
    printf("SHIM_AUDIT_SUMMARY: failures=%d\n", failures);
    return failures ? 1 : 0;
}
