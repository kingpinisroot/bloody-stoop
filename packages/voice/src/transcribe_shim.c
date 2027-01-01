#define _GNU_SOURCE 1
/* Gate 8b C shim (fix-loop hardened): thin, ownership-explicit bridge
 * between Blood FFI and transcribe-cpp 0.6.0 (vendored under ../vendor/).
 *
 * Handle safety: Blood never sees a raw C pointer. Every model, session
 * and VAD session is registered in a fixed handle table and referenced
 * by a generation-tagged u64 id ((generation << 32) | (index+1)). Freeing
 * an entry bumps its generation, so a stale or aliased id can never be
 * resolved to freed memory again: it fails cleanly with BST_ERR_BAD_ARG
 * instead of use-after-free or double-free. A model cannot be freed
 * while derived sessions are still registered (BST_ERR_BUSY).
 *
 * Locking: one compute lock serializes all library compute/lifecycle
 * calls that use resolved pointers. Compute calls (run/VAD feed) use
 * try-lock and fail closed with BST_ERR_BUSY when another compute call
 * is in flight (never block, never race, never deadlock on re-entry).
 * Lifecycle calls (free/reset/text-take/session-init) take the lock
 * blocking, so an in-flight compute always finishes before its objects
 * are freed or reset. A short registry lock protects the table itself;
 * lock order is always compute -> registry. Loads take no compute lock
 * (the library documents model load as thread-safe) but run the
 * once-only backend initialization first.
 *
 * Backend init runs exactly once via pthread_once (log sink silenced
 * before anything else), before any model use, from any thread.
 *
 * Status codes: 0 == TRANSCRIBE_OK. Non-negative codes are
 * transcribe_status values; negative codes are shim-local:
 * -100 busy, -102 invalid argument/stale handle, -103 table full.
 *
 * Text: bst_run_text runs AND snapshots the result into a fresh
 * malloc'd copy under ONE lock acquisition, returning a
 * generation-tagged handle (never a pointer). The caller copies the
 * snapshot out into its own buffer (bst_text_len/bst_text_copy) and
 * releases it with bst_release_text; a stale handle whose slot was
 * reused fails validation (-102), so no ABA aliasing is possible.
 * Allocation failure is -104, never an empty success. No borrowed
 * library pointer ever crosses to Blood.
 *
 * Compute lock acquisition: bst_run_text and bst_vad_feed_batch use a timed
 * lock (2 s) so a frame/run submitted during another compute waits for
 * it instead of being dropped; only a genuine overrun reports BUSY.
 * Lifecycle calls (free/reset/session-init) block until in-flight
 * compute finishes.
 */
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdatomic.h>
#include <time.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <stdio.h>
#include <pthread.h>
#include "transcribe.h"
#include "transcribe/vad.h"

#define BST_ERR_BUSY (-100)
#define BST_ERR_BAD_ARG (-102)
#define BST_ERR_FULL (-103)
#define BST_ERR_OOM (-104)
#define BST_ERR_PROTOCOL (-105)
#define BST_ERR_NO_PROBS (-106)
#define BST_COMPUTE_TIMEOUT_SEC 2
#define BST_BACKEND_CPU 1
#define BST_MAX_HANDLES 128

enum bst_kind { BST_FREE = 0, BST_MODEL = 1, BST_SESSION = 2, BST_VAD = 3 };

struct bst_entry {
    uint32_t gen;          /* bumped on every free; 0 = never used */
    int kind;              /* enum bst_kind */
    void *ptr;             /* library object */
    uint64_t model_handle; /* parent model id for SESSION/VAD, else 0 */
};

static struct bst_entry bst_table[BST_MAX_HANDLES];
static atomic_ullong bst_load_counter = 0;
static pthread_mutex_t bst_reg_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t bst_compute_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_once_t bst_init_once = PTHREAD_ONCE_INIT;
static int bst_init_status = BST_ERR_BAD_ARG;
static char bst_empty_text[] = "";
#define BST_MAX_TEXT 64
struct bst_text_slot { uint32_t gen; char *copy; };
static struct bst_text_slot bst_texts[BST_MAX_TEXT];

static void bst_do_init(void) {
    /* Silence library logging before any model/thread exists (the
     * library documents log_set as startup-only). NULL callback drops
     * all library diagnostics; errors still surface as status codes. */
    transcribe_log_set(0, 0);
    bst_init_status = (int)transcribe_init_backends_default();
}

static int bst_ensure_init(void) {
    pthread_once(&bst_init_once, bst_do_init);
    return bst_init_status;
}

static uint64_t bst_encode(uint32_t idx, uint32_t gen) {
    return ((uint64_t)gen << 32) | (uint64_t)(idx + 1u);
}

/* Caller must hold bst_reg_lock. Returns library ptr or NULL. */
static void *bst_resolve_locked(uint64_t handle, int kind) {
    uint32_t low = (uint32_t)(handle & 0xffffffffu);
    uint32_t gen = (uint32_t)(handle >> 32);
    if (low == 0 || low > BST_MAX_HANDLES || gen == 0) return 0;
    struct bst_entry *e = &bst_table[low - 1u];
    if (e->kind != kind || e->gen != gen) return 0;
    return e->ptr;
}

/* Caller must hold bst_reg_lock. Returns encoded handle or 0. */
static uint64_t bst_insert_locked(int kind, void *ptr, uint64_t model_handle) {
    for (uint32_t i = 0; i < BST_MAX_HANDLES; i++) {
        if (bst_table[i].kind == BST_FREE) {
            bst_table[i].gen += 1u;
            if (bst_table[i].gen == 0) bst_table[i].gen = 1u;
            bst_table[i].kind = kind;
            bst_table[i].ptr = ptr;
            bst_table[i].model_handle = model_handle;
            return bst_encode(i, bst_table[i].gen);
        }
    }
    return 0;
}

/* Caller must hold bst_reg_lock and bst_compute_lock. Kills the entry
 * (generation bump) and returns the library ptr, or NULL if stale. */
static void *bst_kill_locked(uint64_t handle, int kind) {
    uint32_t low = (uint32_t)(handle & 0xffffffffu);
    uint32_t gen = (uint32_t)(handle >> 32);
    if (low == 0 || low > BST_MAX_HANDLES || gen == 0) return 0;
    struct bst_entry *e = &bst_table[low - 1u];
    if (e->kind != kind || e->gen != gen) return 0;
    void *ptr = e->ptr;
    e->kind = BST_FREE;
    e->ptr = 0;
    e->model_handle = 0;
    e->gen += 1u;
    if (e->gen == 0) e->gen = 1u;
    return ptr;
}


/* Timed compute-lock acquisition for compute calls: waits up to
 * BST_COMPUTE_TIMEOUT_SEC for an in-flight compute to finish instead
 * of dropping the caller's frame/run. Returns 0 on acquire. */
static int bst_compute_lock_timed(void) {
    struct timespec deadline;
    clock_gettime(CLOCK_REALTIME, &deadline);
    deadline.tv_sec += BST_COMPUTE_TIMEOUT_SEC;
    return pthread_mutex_timedlock(&bst_compute_lock, &deadline);
}

/* Boundary PCM validation: the vendored library requires every sample to
 * be finite (transcribe.h run/feed contracts). Checking here, before any
 * lock or native call, rejects NaN/+Inf/-Inf deterministically with
 * BST_ERR_BAD_ARG and leaves native session state and previous results
 * untouched. n == 0 is trivially valid (VAD feed allows it). */
static int bst_pcm_finite(const float *pcm, size_t n) {
    if (!pcm) return n == 0 ? 0 : BST_ERR_BAD_ARG;
    for (size_t i = 0; i < n; i++) {
        if (!isfinite(pcm[i])) return BST_ERR_BAD_ARG;
    }
    return 0;
}

int bst_init_backends(void) { return bst_ensure_init(); }

const char *bst_version(void) { return transcribe_version(); }

const char *bst_status_string(int code) {
    if (code == BST_ERR_BUSY) return "busy: another compute or lifecycle call is in flight";
    if (code == BST_ERR_BAD_ARG) return "invalid argument or stale handle";
    if (code == BST_ERR_FULL) return "native handle table full";
    if (code == BST_ERR_OOM) return "out of memory copying transcript";
    if (code == BST_ERR_PROTOCOL) return "native protocol error (null or non-finite probabilities)";
    if (code == BST_ERR_NO_PROBS) return "native returned no probabilities for a complete frame";
    if (code == -107) return "model hash mismatch at native boundary";
    if (code == -108) return "unknown model id (not in compiled native catalog)";
    return transcribe_status_string(code);
}


/* --- SHA-256 (FIPS 180-4), self-contained --- */
struct bst_sha256 {
    uint32_t h[8];
    uint64_t total;
    unsigned char block[64];
    size_t block_len;
};
static const uint32_t bst_sha_k[64] = {
    0x428a2f98u,0x71374491u,0xb5c0fbcfu,0xe9b5dba5u,0x3956c25bu,0x59f111f1u,0x923f82a4u,0xab1c5ed5u,
    0xd807aa98u,0x12835b01u,0x243185beu,0x550c7dc3u,0x72be5d74u,0x80deb1feu,0x9bdc06a7u,0xc19bf174u,
    0xe49b69c1u,0xefbe4786u,0x0fc19dc6u,0x240ca1ccu,0x2de92c6fu,0x4a7484aau,0x5cb0a9dcu,0x76f988dau,
    0x983e5152u,0xa831c66du,0xb00327c8u,0xbf597fc7u,0xc6e00bf3u,0xd5a79147u,0x06ca6351u,0x14292967u,
    0x27b70a85u,0x2e1b2138u,0x4d2c6dfcu,0x53380d13u,0x650a7354u,0x766a0abbu,0x81c2c92eu,0x92722c85u,
    0xa2bfe8a1u,0xa81a664bu,0xc24b8b70u,0xc76c51a3u,0xd192e819u,0xd6990624u,0xf40e3585u,0x106aa070u,
    0x19a4c116u,0x1e376c08u,0x2748774cu,0x34b0bcb5u,0x391c0cb3u,0x4ed8aa4au,0x5b9cca4fu,0x682e6ff3u,
    0x748f82eeu,0x78a5636fu,0x84c87814u,0x8cc70208u,0x90befffau,0xa4506cebu,0xbef9a3f7u,0xc67178f2u
};
#define BST_ROTR(x, n) (((x) >> (n)) | ((x) << (32u - (n))))
static void bst_sha256_block(struct bst_sha256 *c, const unsigned char *p) {
    uint32_t w[64];
    for (int i = 0; i < 16; i++)
        w[i] = ((uint32_t)p[i*4] << 24) | ((uint32_t)p[i*4+1] << 16) | ((uint32_t)p[i*4+2] << 8) | (uint32_t)p[i*4+3];
    for (int i = 16; i < 64; i++) {
        uint32_t s0 = BST_ROTR(w[i-15], 7) ^ BST_ROTR(w[i-15], 18) ^ (w[i-15] >> 3);
        uint32_t s1 = BST_ROTR(w[i-2], 17) ^ BST_ROTR(w[i-2], 19) ^ (w[i-2] >> 10);
        w[i] = w[i-16] + s0 + w[i-7] + s1;
    }
    uint32_t a=c->h[0],b=c->h[1],cc=c->h[2],d=c->h[3],e=c->h[4],f=c->h[5],g=c->h[6],h=c->h[7];
    for (int i = 0; i < 64; i++) {
        uint32_t s1 = BST_ROTR(e,6) ^ BST_ROTR(e,11) ^ BST_ROTR(e,25);
        uint32_t ch = (e & f) ^ (~e & g);
        uint32_t t1 = h + s1 + ch + bst_sha_k[i] + w[i];
        uint32_t s0 = BST_ROTR(a,2) ^ BST_ROTR(a,13) ^ BST_ROTR(a,22);
        uint32_t maj = (a & b) ^ (a & cc) ^ (b & cc);
        uint32_t t2 = s0 + maj;
        h=g; g=f; f=e; e=d+t1; d=cc; cc=b; b=a; a=t1+t2;
    }
    c->h[0]+=a; c->h[1]+=b; c->h[2]+=cc; c->h[3]+=d; c->h[4]+=e; c->h[5]+=f; c->h[6]+=g; c->h[7]+=h;
}
static void bst_sha256_init(struct bst_sha256 *c) {
    static const uint32_t h0[8] = {0x6a09e667u,0xbb67ae85u,0x3c6ef372u,0xa54ff53au,0x510e527fu,0x9b05688cu,0x1f83d9abu,0x5be0cd19u};
    memcpy(c->h, h0, sizeof h0);
    c->total = 0; c->block_len = 0;
}
static void bst_sha256_update(struct bst_sha256 *c, const unsigned char *data, size_t len) {
    c->total += len;
    while (len > 0) {
        size_t take = 64 - c->block_len;
        if (take > len) take = len;
        memcpy(c->block + c->block_len, data, take);
        c->block_len += take; data += take; len -= take;
        if (c->block_len == 64) { bst_sha256_block(c, c->block); c->block_len = 0; }
    }
}
static void bst_sha256_final(struct bst_sha256 *c, unsigned char out[32]) {
    uint64_t bits = c->total * 8u;
    unsigned char pad = 0x80;
    bst_sha256_update(c, &pad, 1);
    unsigned char zero = 0;
    while (c->block_len != 56) bst_sha256_update(c, &zero, 1);
    /* NOTE: update() above incremented total; use saved bits for length */
    unsigned char lenbuf[8];
    for (int i = 0; i < 8; i++) lenbuf[i] = (unsigned char)(bits >> (56 - i*8));
    /* feed length without touching total semantics further */
    for (int i = 0; i < 8; i++) {
        c->block[c->block_len++] = lenbuf[i];
        if (c->block_len == 64) { bst_sha256_block(c, c->block); c->block_len = 0; }
    }
    for (int i = 0; i < 8; i++) {
        out[i*4] = (unsigned char)(c->h[i] >> 24);
        out[i*4+1] = (unsigned char)(c->h[i] >> 16);
        out[i*4+2] = (unsigned char)(c->h[i] >> 8);
        out[i*4+3] = (unsigned char)(c->h[i]);
    }
}
static int bst_load_from_path(const char *path, uint64_t *out_model) {
    struct transcribe_model_load_params lp;
    transcribe_model_load_params_init(&lp);
    lp.backend = TRANSCRIBE_BACKEND_CPU;
    lp.no_mmap = true; /* weights copied: a later in-place file change can
                          never SIGBUS a live model */
    struct transcribe_model *m = 0;
    int st = (int)transcribe_model_load_file(path, &lp, &m);
    if (st != 0 || !m) return st != 0 ? st : BST_ERR_BAD_ARG;
    pthread_mutex_lock(&bst_reg_lock);
    uint64_t h = bst_insert_locked(BST_MODEL, m, 0);
    pthread_mutex_unlock(&bst_reg_lock);
    if (!h) {
        transcribe_model_free(m);
        return BST_ERR_FULL;
    }
    atomic_fetch_add(&bst_load_counter, 1);
    *out_model = h;
    return 0;
}

/* Compiled native catalog: the ONLY trust anchor for model identity
 * at the FFI boundary. Callers name a model by id; the expected digest
 * and size live here, never in caller-selected arguments. Mirrors the
 * Blood catalog (catalog.blood); drift fails closed (hash mismatch)
 * and is caught by the integration tests loading every used pin. */
struct bst_catalog_entry {
    const char *id;
    uint64_t size;
    unsigned char sha256[32];
    int is_vad;
};
#ifdef BST_TEST_DIGEST_BYTES
/* Test-only catalog (see tests_c/runner): single entry whose digest
 * and size come from the build flags. Production builds never define
 * BST_TEST_DIGEST_BYTES. */
static const struct bst_catalog_entry bst_catalog[] = {
    { "vad", BST_TEST_SIZE, BST_TEST_DIGEST_BYTES, 1 },
};
#else
static const struct bst_catalog_entry bst_catalog[] = {
    { "parakeet", 740363168, {0x00,0x7a,0x59,0x76,0x1e,0x92,0x58,0x77,0x9f,0x18,0x9d,0xf3,0x96,0xb5,0x0d,0x12,0xb8,0x3b,0xb5,0xb7,0x9e,0x66,0xdf,0x4b,0x95,0x5c,0x23,0x0d,0x2f,0x2a,0x0a,0x59}, 0 },
    { "whisper-turbo", 619628096, {0x06,0xfc,0x99,0x23,0xc0,0x9f,0xb3,0xae,0x87,0x8e,0xa1,0x2c,0x34,0xd1,0xbe,0x3e,0xd1,0x8f,0xad,0x03,0x9a,0xb1,0x4b,0x4b,0x04,0x5c,0x7b,0x6c,0x40,0xaf,0x56,0xb2}, 0 },
    { "whisper-small", 269751136, {0x9b,0x9c,0x88,0x11,0xbb,0xcc,0x82,0xa7,0x76,0x6f,0x0f,0xb0,0x92,0x56,0x14,0xbd,0xac,0xb0,0x92,0x3b,0x2c,0xc6,0x30,0xda,0xea,0xc1,0x71,0x08,0xb6,0x55,0xb8,0x60}, 0 },
    { "vad", 1241056, {0x0d,0x87,0x1a,0x80,0x0c,0x42,0x0f,0xdd,0x5d,0x1b,0x17,0xa3,0xae,0xa4,0x29,0x6d,0x1c,0x39,0x60,0x8f,0x0f,0xf4,0xa9,0x29,0x5e,0xb7,0x64,0x57,0xeb,0x1c,0x88,0xe6}, 1 },
};
#endif

#define BST_ERR_UNKNOWN_ID (-108)

static const struct bst_catalog_entry *bst_catalog_lookup(const char *model_id) {
    if (!model_id) return 0;
    size_t len = strnlen(model_id, 64);
    if (len == 64 || len == 0) return 0;
    for (size_t i = 0; i < sizeof(bst_catalog) / sizeof(bst_catalog[0]); i++) {
        const char *id = bst_catalog[i].id;
        if (strlen(id) == len && memcmp(id, model_id, len) == 0) return &bst_catalog[i];
    }
    return 0;
}

static int bst_write_all(int fd, const unsigned char *buf, size_t len) {
    while (len > 0) {
        ssize_t n = write(fd, buf, len);
        if (n <= 0) return -1;
        buf += (size_t)n;
        len -= (size_t)n;
    }
    return 0;
}

/* The ONLY model-loading entry point. Single pass over the caller's
 * fd: bytes are hashed while being copied into a fresh memfd, the
 * digest is compared against the compiled catalog, the memfd is
 * sealed (WRITE/GROW/SHRINK) and only then loaded via
 * /proc/self/fd/<memfd>. The bytes hashed are exactly the bytes
 * loaded, and after sealing no writer (including the fd's owner)
 * can mutate them. The caller's fd is rewound and left open. */
int bst_load_model_fd(int fd, const char *model_id, uint64_t *out_model) {
    if (fd < 0 || !out_model) return BST_ERR_BAD_ARG;
    *out_model = 0;
    const struct bst_catalog_entry *entry = bst_catalog_lookup(model_id);
    if (!entry) return BST_ERR_UNKNOWN_ID;
    int ist = bst_ensure_init();
    if (ist != 0) return ist;
    if (lseek(fd, 0, SEEK_SET) < 0) return BST_ERR_BAD_ARG;
    int mfd = memfd_create("bst-model", MFD_CLOEXEC | MFD_ALLOW_SEALING);
    if (mfd < 0) return BST_ERR_OOM;
    struct bst_sha256 c;
    bst_sha256_init(&c);
    unsigned char buf[65536];
    uint64_t left = entry->size;
    int rc = 0;
    while (left > 0) {
        size_t want = left > sizeof buf ? sizeof buf : (size_t)left;
        ssize_t n = read(fd, buf, want);
        if (n <= 0) { rc = -107; break; }
        bst_sha256_update(&c, buf, (size_t)n);
        if (bst_write_all(mfd, buf, (size_t)n) != 0) { rc = BST_ERR_OOM; break; }
        left -= (uint64_t)n;
    }
    if (rc == 0) {
        unsigned char extra;
        if (read(fd, &extra, 1) != 0) rc = -107;
    }
    if (rc == 0) {
        unsigned char digest[32];
        bst_sha256_final(&c, digest);
        if (memcmp(digest, entry->sha256, 32) != 0) rc = -107;
    }
    if (rc == 0 && fcntl(mfd, F_ADD_SEALS, F_SEAL_WRITE | F_SEAL_GROW | F_SEAL_SHRINK) < 0)
        rc = BST_ERR_PROTOCOL;
    if (rc == 0) {
        char procpath[64];
        snprintf(procpath, sizeof procpath, "/proc/self/fd/%d", mfd);
        rc = bst_load_from_path(procpath, out_model);
    }
    close(mfd);
    return rc;
}

/* Shared free path: blocking compute lock (an in-flight compute on any
 * session finishes first), registry kill under reg lock, library free
 * while still holding compute lock. Stale ids are a clean error. */
int bst_model_free(uint64_t model) {
    pthread_mutex_lock(&bst_compute_lock);
    pthread_mutex_lock(&bst_reg_lock);
    void *ptr = bst_resolve_locked(model, BST_MODEL);
    if (!ptr) {
        pthread_mutex_unlock(&bst_reg_lock);
        pthread_mutex_unlock(&bst_compute_lock);
        return BST_ERR_BAD_ARG;
    }
    for (uint32_t i = 0; i < BST_MAX_HANDLES; i++) {
        if (bst_table[i].kind != BST_FREE && bst_table[i].model_handle == model) {
            pthread_mutex_unlock(&bst_reg_lock);
            pthread_mutex_unlock(&bst_compute_lock);
            return BST_ERR_BUSY; /* derived sessions still alive */
        }
    }
    void *dead = bst_kill_locked(model, BST_MODEL);
    pthread_mutex_unlock(&bst_reg_lock);
    if (dead) transcribe_model_free((struct transcribe_model *)dead);
    pthread_mutex_unlock(&bst_compute_lock);
    return dead ? 0 : BST_ERR_BAD_ARG;
}

uint64_t bst_load_count(void) { return atomic_load(&bst_load_counter); }

int bst_session_init(uint64_t model, int n_threads, uint64_t *out_session) {
    if (!model || !out_session) return BST_ERR_BAD_ARG;
    if (n_threads < 0) return BST_ERR_BAD_ARG;
    *out_session = 0;
    (void)bst_ensure_init();
    pthread_mutex_lock(&bst_compute_lock);
    pthread_mutex_lock(&bst_reg_lock);
    void *mptr = bst_resolve_locked(model, BST_MODEL);
    pthread_mutex_unlock(&bst_reg_lock);
    if (!mptr) {
        pthread_mutex_unlock(&bst_compute_lock);
        return BST_ERR_BAD_ARG;
    }
    struct transcribe_session_params sp;
    transcribe_session_params_init(&sp);
    sp.n_threads = n_threads;
    struct transcribe_session *s = 0;
    int st = (int)transcribe_session_init((struct transcribe_model *)mptr, &sp, &s);
    if (st == 0 && s) {
        pthread_mutex_lock(&bst_reg_lock);
        uint64_t h = bst_insert_locked(BST_SESSION, s, model);
        pthread_mutex_unlock(&bst_reg_lock);
        if (!h) {
            transcribe_session_free(s);
            st = BST_ERR_FULL;
        } else {
            *out_session = h;
        }
    }
    pthread_mutex_unlock(&bst_compute_lock);
    return st;
}

int bst_session_free(uint64_t session) {
    pthread_mutex_lock(&bst_compute_lock);
    pthread_mutex_lock(&bst_reg_lock);
    void *dead = bst_kill_locked(session, BST_SESSION);
    pthread_mutex_unlock(&bst_reg_lock);
    if (dead) transcribe_session_free((struct transcribe_session *)dead);
    pthread_mutex_unlock(&bst_compute_lock);
    return dead ? 0 : BST_ERR_BAD_ARG;
}

/* Atomic run+copy under ONE compute-lock acquisition. On success
 * *out_handle is a generation-tagged handle to an immutable malloc'd
 * copy of THIS run's transcript; the caller copies it out with
 * bst_text_copy and releases it with bst_release_text. Handle reuse
 * after release bumps the generation, so a stale handle can never
 * alias a newer copy (no ABA). No raw pointer crosses the FFI. */
static uint64_t bst_text_encode(uint32_t idx, uint32_t gen) {
    return ((uint64_t)gen << 32) | (uint64_t)(idx + 1u);
}
static int bst_text_resolve_locked(uint64_t handle, char **out_copy) {
    uint32_t low = (uint32_t)(handle & 0xffffffffu);
    uint32_t gen = (uint32_t)(handle >> 32);
    if (low == 0 || low > BST_MAX_TEXT || gen == 0) return -1;
    struct bst_text_slot *s = &bst_texts[low - 1u];
    if (!s->copy || s->gen != gen) return -1;
    *out_copy = s->copy;
    return 0;
}
int bst_run_text(uint64_t session, const float *pcm, size_t n,
                 int lang, uint64_t *out_handle) {
    if (!out_handle) return BST_ERR_BAD_ARG;
    *out_handle = 0;
    if (!session || !pcm || n == 0 || n > 0x7fffffffu) return BST_ERR_BAD_ARG;
    if (lang < 0 || lang > 2) return BST_ERR_BAD_ARG;
    if (bst_pcm_finite(pcm, n) != 0) return BST_ERR_BAD_ARG;
    if (bst_compute_lock_timed() != 0) return BST_ERR_BUSY;
    pthread_mutex_lock(&bst_reg_lock);
    void *sptr = bst_resolve_locked(session, BST_SESSION);
    pthread_mutex_unlock(&bst_reg_lock);
    if (!sptr) {
        pthread_mutex_unlock(&bst_compute_lock);
        return BST_ERR_BAD_ARG;
    }
    struct transcribe_run_params rp;
    transcribe_run_params_init(&rp);
    rp.language = (lang == 1) ? "de" : (lang == 2) ? "en" : 0;
    int st = (int)transcribe_run((struct transcribe_session *)sptr, pcm, (int)n, &rp);
    if (st == 0) {
        const char *txt = transcribe_full_text((const struct transcribe_session *)sptr);
        if (!txt) txt = "";
        size_t len = strlen(txt);
        char *copy = (char *)malloc(len + 1u);
        if (!copy) {
            st = BST_ERR_OOM;
        } else {
            memcpy(copy, txt, len + 1u);
            pthread_mutex_lock(&bst_reg_lock);
            uint64_t handle = 0;
            for (uint32_t i2 = 0; i2 < BST_MAX_TEXT; i2++) {
                if (!bst_texts[i2].copy) {
                    bst_texts[i2].gen += 1u;
                    if (bst_texts[i2].gen == 0) bst_texts[i2].gen = 1u;
                    bst_texts[i2].copy = copy;
                    handle = bst_text_encode(i2, bst_texts[i2].gen);
                    break;
                }
            }
            pthread_mutex_unlock(&bst_reg_lock);
            if (!handle) {
                free(copy);
                st = BST_ERR_OOM;
            } else {
                *out_handle = handle;
            }
        }
    }
    pthread_mutex_unlock(&bst_compute_lock);
    return st;
}

/* The registry lock is held across the ENTIRE dereference (resolve +
 * strlen/memcpy). bst_release_text can only remove/free a slot while
 * holding that same lock, so a concurrent release either happens before
 * resolution (clean -102) or after the copy finished - never between
 * resolving the pointer and reading its bytes (the round-6 UAF race). */
int bst_text_len(uint64_t handle, uint64_t *out_len) {
    if (!out_len) return BST_ERR_BAD_ARG;
    *out_len = 0;
    pthread_mutex_lock(&bst_reg_lock);
    char *copy = 0;
    int ok = bst_text_resolve_locked(handle, &copy) == 0;
    if (ok) *out_len = (uint64_t)strlen(copy);
    pthread_mutex_unlock(&bst_reg_lock);
    return ok ? 0 : BST_ERR_BAD_ARG;
}

/* Copy the snapshot (including NUL) into the caller's buffer. The
 * buffer must hold len+1 bytes; *out_len always reports the needed
 * length so a short buffer is a retryable -105, never truncation. The
 * whole read happens under the registry lock (see bst_text_len). */
int bst_text_copy(uint64_t handle, unsigned char *buf, size_t cap,
                  uint64_t *out_len) {
    if (!buf || !out_len) return BST_ERR_BAD_ARG;
    *out_len = 0;
    pthread_mutex_lock(&bst_reg_lock);
    char *copy = 0;
    int ok = bst_text_resolve_locked(handle, &copy) == 0;
    if (!ok) {
        pthread_mutex_unlock(&bst_reg_lock);
        return BST_ERR_BAD_ARG;
    }
    size_t len = strlen(copy);
    *out_len = (uint64_t)len;
    if (cap < len + 1u) {
        pthread_mutex_unlock(&bst_reg_lock);
        return BST_ERR_PROTOCOL;
    }
    memcpy(buf, copy, len + 1u);
    pthread_mutex_unlock(&bst_reg_lock);
    return 0;
}

int bst_release_text(uint64_t handle) {
    pthread_mutex_lock(&bst_reg_lock);
    char *copy = 0;
    if (bst_text_resolve_locked(handle, &copy) != 0) {
        pthread_mutex_unlock(&bst_reg_lock);
        return BST_ERR_BAD_ARG;
    }
    uint32_t low = (uint32_t)(handle & 0xffffffffu);
    bst_texts[low - 1u].copy = 0;
    bst_texts[low - 1u].gen += 1u;
    if (bst_texts[low - 1u].gen == 0) bst_texts[low - 1u].gen = 1u;
    pthread_mutex_unlock(&bst_reg_lock);
    free(copy);
    return 0;
}

int bst_vad_session_init(uint64_t model, uint64_t *out_vad) {
    if (!model || !out_vad) return BST_ERR_BAD_ARG;
    *out_vad = 0;
    (void)bst_ensure_init();
    pthread_mutex_lock(&bst_compute_lock);
    pthread_mutex_lock(&bst_reg_lock);
    void *mptr = bst_resolve_locked(model, BST_MODEL);
    pthread_mutex_unlock(&bst_reg_lock);
    if (!mptr) {
        pthread_mutex_unlock(&bst_compute_lock);
        return BST_ERR_BAD_ARG;
    }
    struct transcribe_vad_session *v = 0;
    int st = (int)transcribe_vad_session_init((struct transcribe_model *)mptr, 0, &v);
    if (st == 0 && v) {
        pthread_mutex_lock(&bst_reg_lock);
        uint64_t h = bst_insert_locked(BST_VAD, v, model);
        pthread_mutex_unlock(&bst_reg_lock);
        if (!h) {
            transcribe_vad_session_free(v);
            st = BST_ERR_FULL;
        } else {
            *out_vad = h;
        }
    }
    pthread_mutex_unlock(&bst_compute_lock);
    return st;
}

int bst_vad_session_free(uint64_t vad) {
    pthread_mutex_lock(&bst_compute_lock);
    pthread_mutex_lock(&bst_reg_lock);
    void *dead = bst_kill_locked(vad, BST_VAD);
    pthread_mutex_unlock(&bst_reg_lock);
    if (dead) transcribe_vad_session_free((struct transcribe_vad_session *)dead);
    pthread_mutex_unlock(&bst_compute_lock);
    return dead ? 0 : BST_ERR_BAD_ARG;
}

/* Feed or end a stream, and copy its newly judged batch while holding
 * the compute lock. An empty batch is legal for either operation. */
#define BST_MAX_PROBS 16
static int bst_vad_batch(uint64_t vad, const float *pcm, size_t n, int flush,
                         int64_t *out_first, float *out_probs,
                         size_t probs_cap, int *out_n) {
    if (!vad || !out_first || !out_probs || !out_n) return BST_ERR_BAD_ARG;
    *out_first = 0;
    *out_n = 0;
    if (n > 0x7fffffffu || bst_pcm_finite(pcm, n) != 0) return BST_ERR_BAD_ARG;
    if (bst_compute_lock_timed() != 0) return BST_ERR_BUSY;
    pthread_mutex_lock(&bst_reg_lock);
    struct transcribe_vad_session *session = bst_resolve_locked(vad, BST_VAD);
    pthread_mutex_unlock(&bst_reg_lock);
    if (!session) {
        pthread_mutex_unlock(&bst_compute_lock);
        return BST_ERR_BAD_ARG;
    }
    int st = flush ? (int)transcribe_vad_stream_flush(session)
                   : (int)transcribe_vad_stream_feed(session, pcm, (int)n);
    if (st == 0) {
        struct transcribe_vad_result res;
        transcribe_vad_result_init(&res);
        st = (int)transcribe_vad_get_result(session, &res);
        if (st == 0) {
            if (res.n_probs < 0 || res.n_probs > BST_MAX_PROBS ||
                (size_t)res.n_probs > probs_cap) {
                st = BST_ERR_PROTOCOL;
            } else if (res.n_probs > 0) {
                const float *probs = transcribe_vad_probs(session);
                if (!probs || bst_pcm_finite(probs, (size_t)res.n_probs) != 0) {
                    st = BST_ERR_PROTOCOL;
                } else {
                    memcpy(out_probs, probs, (size_t)res.n_probs * sizeof(*probs));
                    *out_first = res.first_frame;
                    *out_n = (int)res.n_probs;
                }
            } else {
                *out_first = res.first_frame;
            }
        }
    }
    pthread_mutex_unlock(&bst_compute_lock);
    return st;
}

int bst_vad_feed_batch(uint64_t vad, const float *pcm, size_t n,
                       int64_t *out_first, float *out_probs, size_t probs_cap,
                       int *out_n) {
    return bst_vad_batch(vad, pcm, n, 0, out_first, out_probs, probs_cap, out_n);
}

int bst_vad_flush_batch(uint64_t vad, int64_t *out_first, float *out_probs,
                        size_t probs_cap, int *out_n) {
    return bst_vad_batch(vad, NULL, 0, 1, out_first, out_probs, probs_cap, out_n);
}

int bst_vad_reset(uint64_t vad) {
    pthread_mutex_lock(&bst_compute_lock);
    pthread_mutex_lock(&bst_reg_lock);
    void *vptr = bst_resolve_locked(vad, BST_VAD);
    pthread_mutex_unlock(&bst_reg_lock);
    if (!vptr) {
        pthread_mutex_unlock(&bst_compute_lock);
        return BST_ERR_BAD_ARG;
    }
    transcribe_vad_stream_reset((struct transcribe_vad_session *)vptr);
    pthread_mutex_unlock(&bst_compute_lock);
    return 0;
}

/* ABI self-check surface: sizeof() of public C structs by enum id
 * (0 model_load_params, 1 session_params, 2 run_params, 24 vad_info,
 * 25 vad_session_params, 27 vad_result). Unknown ids return 0. */
uint64_t bst_abi_size(int which) {
    if (which < 0 || which > 33) return 0;
    return (uint64_t)transcribe_abi_struct_size((transcribe_abi_struct)which);
}

/* Room for audio while the recorder's reader is busy. Our own child's
 * stdout pipe; returns its real size in bytes, or 0. */
int bst_recorder_pipe(int pid) {
    char path[40];
    if (pid <= 0) return 0;
    snprintf(path, sizeof path, "/proc/%d/fd/1", pid);
    int fd = open(path, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0) return 0;
    (void)fcntl(fd, F_SETPIPE_SZ, 1 << 20);
    int size = fcntl(fd, F_GETPIPE_SZ);
    close(fd);
    return size > 0 ? size : 0;
}

uint64_t bst_abi_align(int which) {
    if (which < 0 || which > 33) return 0;
    return (uint64_t)transcribe_abi_struct_align((transcribe_abi_struct)which);
}
