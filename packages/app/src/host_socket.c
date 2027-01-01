#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <time.h>
#include <unistd.h>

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
