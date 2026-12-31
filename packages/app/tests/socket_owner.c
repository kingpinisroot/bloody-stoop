// Synthetic owner and deadline checks. No privilege changes or desktop.
#include "../src/host_socket.c"
#include <assert.h>

int main(void) {
    int pair[2];
    assert(socketpair(AF_UNIX, SOCK_STREAM, 0, pair) == 0);
    struct stat s;
    assert(fstat(pair[0], &s) == 0);
    assert(owned(pair[0], s.st_mode & (S_IFMT | 07777)));
    assert(!owner_matches(&s, s.st_mode & (S_IFMT | 07777), s.st_uid ^ 1));
    assert(!owned(pair[0], S_IFDIR | 0700));
    unsigned char b[8192] = {0};
    uint64_t end = bsa_now() + 50;
    while (bsa_send(pair[0], b, sizeof b, end) > 0) {}
    assert(bsa_now() >= end);
    assert(bsa_now() < end + 1000);
    assert(bsa_recv(pair[0], b, sizeof b, end) < 0);
    close(pair[0]);
    close(pair[1]);
}
