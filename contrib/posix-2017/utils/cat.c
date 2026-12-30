#include "common.h"
static void cat(int fd, const char *name) {
    char buf[65536];
    ssize_t n;
    while ((n = read(fd, buf, sizeof buf)) != 0) {
        if (n < 0) { if (errno == EINTR) continue; warn(name); return; }
        for (ssize_t off = 0; off < n;) {
            ssize_t w = write(1, buf + off, (size_t)(n - off));
            if (w < 0) die(1, "write error: %s", strerror(errno));
            off += w;
        }
    }
}
int main(int argc, char **argv) {
    prog = "cat";
    int c; while ((c = getopt(argc, argv, "u")) != -1) if (c != 'u') return 2;
    NEXT(argv, argc);
    if (!argc) cat(0, "stdin");
    for (int i = 0; i < argc; i++) {
        if (!strcmp(argv[i], "-")) { cat(0, "stdin"); continue; }
        int fd = open(argv[i], O_RDONLY);
        if (fd < 0) { warn(argv[i]); continue; }
        cat(fd, argv[i]);
        close(fd);
    }
    return status;
}
