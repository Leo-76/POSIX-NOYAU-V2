#include "common.h"
int main(int argc, char **argv) {
    prog = "tee";
    int flags = O_WRONLY | O_CREAT | O_TRUNC, c;
    while ((c = getopt(argc, argv, "ai")) != -1) {
        if (c == 'a') flags = O_WRONLY | O_CREAT | O_APPEND; else if (c == 'i') signal(SIGINT, SIG_IGN); else return 2;
    }
    NEXT(argv, argc);
    int *fd = xrealloc(NULL, (size_t)(argc + 1) * sizeof *fd), n = 1;
    fd[0] = 1;
    for (int i = 0; i < argc; i++) { int f = open(argv[i], flags, 0666); if (f < 0) warn(argv[i]); else fd[n++] = f; }
    char buf[65536];
    ssize_t r;
    while ((r = read(0, buf, sizeof buf)) > 0)
        for (int i = 0; i < n; i++)
            for (ssize_t off = 0; fd[i] >= 0 && off < r;) {
                ssize_t w = write(fd[i], buf + off, (size_t)(r - off));
                if (w < 0) { warn("write"); fd[i] = -1; } else off += w;
            }
    if (r < 0) warn("stdin");
    return status;
}
