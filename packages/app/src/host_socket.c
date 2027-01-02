#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/un.h>
#include <time.h>
#include <unistd.h>
#include <xcb/xcb.h>

// Pin both directories and the socket inode. Linux resolves /proc/self/fd
// to the opened socket, even if a pathname is swapped after verification.
static int owner_matches(const struct stat *s, mode_t mode, uid_t uid) {
    return s->st_uid == uid && (s->st_mode & (S_IFMT | 07777)) == mode;
}

static int owned(int fd, mode_t mode) {
    struct stat s;
    return fd >= 0 && !fstat(fd, &s) && owner_matches(&s, mode, geteuid());
}

int32_t bsa_connect(const unsigned char *runtime, size_t len) {
    char path[108];
    if (!len || len >= sizeof path || runtime[0] != '/' || memchr(runtime, 0, len)) return -1;
    memcpy(path, runtime, len);
    path[len] = 0;
    int flags = O_PATH | O_NOFOLLOW | O_CLOEXEC;
    int rt = open(path, flags | O_DIRECTORY), dir = -1, node = -1, fd = -1;
    if (!owned(rt, S_IFDIR | 0700)) goto done;
    dir = openat(rt, "bloody-stoopd", flags | O_DIRECTORY);
    if (!owned(dir, S_IFDIR | 0700)) goto done;
    node = openat(dir, "daemon.sock", flags);
    if (!owned(node, S_IFSOCK | 0600)) goto done;
    struct sockaddr_un addr = {.sun_family = AF_UNIX};
    snprintf(addr.sun_path, sizeof addr.sun_path, "/proc/self/fd/%d", node);
    fd = socket(AF_UNIX, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
    if (fd < 0) goto done;
    struct ucred peer;
    socklen_t size = sizeof peer;
    // A full AF_UNIX backlog returns EAGAIN immediately. Never retry.
    if (connect(fd, (struct sockaddr *)&addr, sizeof addr) ||
        getsockopt(fd, SOL_SOCKET, SO_PEERCRED, &peer, &size) ||
        size != sizeof peer || peer.uid != geteuid()) {
        close(fd);
        fd = -1;
    }
done:
    if (node >= 0) close(node);
    if (dir >= 0) close(dir);
    if (rt >= 0) close(rt);
    return fd;
}

// Asks the service at the other end of this connection to quit, and waits until it is gone.
// The kernel names that process, and only our own program is asked. 1: gone.
int32_t bsa_end_service(int32_t fd, int32_t wait_ms) {
    static const char name[] = "/bloody-stoop-desktop", replaced[] = " (deleted)";
    struct ucred peer;
    socklen_t size = sizeof peer;
    int pidfd = -1;
    if (getsockopt(fd, SOL_SOCKET, SO_PEERCRED, &peer, &size) || size != sizeof peer ||
        peer.uid != geteuid() || peer.pid <= 1) return 0;
    size = sizeof pidfd;
    if (getsockopt(fd, SOL_SOCKET, SO_PEERPIDFD, &pidfd, &size) || pidfd < 0) return 0;
    char link[32], path[4096];
    snprintf(link, sizeof link, "/proc/%d/exe", peer.pid);
    ssize_t n = readlink(link, path, sizeof path - 1);
    size_t len = n > 0 ? (size_t)n : 0, end = sizeof replaced - 1;
    path[len] = 0;
    // A package update takes the running program off the disk.
    if (len > end && !strcmp(path + len - end, replaced)) path[len -= end] = 0;
    struct pollfd p = {.fd = pidfd, .events = POLLIN};
    end = sizeof name - 1;
    // The number could belong to another process by now, the pidfd never does.
    int32_t gone = len > end && !strcmp(path + len - end, name) &&
                   !syscall(SYS_pidfd_send_signal, pidfd, SIGTERM, NULL, 0) && poll(&p, 1, wait_ms) == 1;
    close(pidfd);
    return gone;
}

uint64_t bsa_now(void) {
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts)) return 0;
    return (uint64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

static int ready(int fd, short events, uint64_t deadline) {
    struct pollfd p = {.fd = fd, .events = events};
    for (;;) {
        uint64_t now = bsa_now();
        if (!now || now >= deadline || deadline - now > 120000) return 0;
        int n = poll(&p, 1, (int)(deadline - now));
        if (n < 0 && errno == EINTR) continue;
        return n > 0 && (p.revents & events);
    }
}

int64_t bsa_send(int32_t fd, const unsigned char *buf, size_t len, uint64_t end) {
    if (!ready(fd, POLLOUT, end)) return -1;
    return send(fd, buf, len, MSG_DONTWAIT | MSG_NOSIGNAL);
}

int64_t bsa_recv(int32_t fd, unsigned char *buf, size_t len, uint64_t end) {
    if (!ready(fd, POLLIN, end)) return -1;
    return recv(fd, buf, len, MSG_DONTWAIT);
}

// GNOME draws no title bar for this toolkit on Wayland: no close button, no way
// to move the window. Through XWayland it does. Runs before any other thread.
int32_t bsa_prefer_x11(void) {
    const char *x = getenv("DISPLAY");
    if (!x || !*x) return 0;
    unsetenv("WAYLAND_DISPLAY");
    unsetenv("WAYLAND_SOCKET");
    return 1;
}

static uint32_t atom(xcb_connection_t *c, const char *name) {
    xcb_intern_atom_reply_t *r = xcb_intern_atom_reply(c, xcb_intern_atom(c, 0, strlen(name), name), NULL);
    uint32_t a = r ? r->atom : 0;
    free(r);
    return a;
}

// First 32-bit items of a window property; returns how many were read.
static int property(xcb_connection_t *c, xcb_window_t w, uint32_t name, uint32_t *out, int max) {
    xcb_get_property_reply_t *r =
        xcb_get_property_reply(c, xcb_get_property(c, 0, w, name, XCB_ATOM_ANY, 0, max), NULL);
    int n = r && r->format == 32 ? xcb_get_property_value_length(r) / 4 : 0;
    if (n > max) n = max;
    if (n) memcpy(out, xcb_get_property_value(r), n * 4);
    free(r);
    return n;
}

// Iconifies the window of this process (pid 0: of the parent) or brings it back.
// GNOME gives a window that comes back the keyboard too, so this is only for
// moments that need the user. Returns 1 if the request was sent; putting away
// first waits up to half a second until the window is off the screen.
int32_t bsa_window_away(int32_t pid, int32_t away) {
    enum { MAX_WINDOWS = 512, ICONIC = 3 };
    xcb_connection_t *c = xcb_connect(NULL, NULL);
    int32_t done = 0;
    if (!pid) pid = getppid();
    if (pid <= 0 || xcb_connection_has_error(c)) goto end;
    xcb_window_t root = xcb_setup_roots_iterator(xcb_get_setup(c)).data->root, mine = 0;
    uint32_t state = atom(c, "WM_STATE"), owner = atom(c, "_NET_WM_PID"), v, windows[MAX_WINDOWS];
    int n = property(c, root, atom(c, "_NET_CLIENT_LIST"), windows, MAX_WINDOWS);
    for (int i = 0; i < n && !mine; i++)
        if (property(c, windows[i], owner, &v, 1) == 1 && v == (uint32_t)pid) mine = windows[i];
    if (!mine) goto end;
    enum { FROM_USER = 2 };
    xcb_client_message_event_t e = {.response_type = XCB_CLIENT_MESSAGE, .format = 32, .window = mine,
                                    .type = atom(c, away ? "WM_CHANGE_STATE" : "_NET_ACTIVE_WINDOW"),
                                    .data.data32 = {away ? ICONIC : FROM_USER}};
    xcb_send_event(c, 0, root, XCB_EVENT_MASK_SUBSTRUCTURE_REDIRECT | XCB_EVENT_MASK_SUBSTRUCTURE_NOTIFY, (char *)&e);
    // The answer says that the server has the request. Hanging up right after sending can lose it.
    xcb_get_input_focus_reply_t *got = xcb_get_input_focus_reply(c, xcb_get_input_focus(c), NULL);
    done = got != NULL;
    free(got);
    for (int i = 0; away && done && i < 20; i++) {
        struct timespec wait = {.tv_nsec = 25000000};
        nanosleep(&wait, NULL);
        if (property(c, mine, state, &v, 1) == 1 && v == ICONIC) break;
    }
end:
    xcb_disconnect(c);
    return done;
}
