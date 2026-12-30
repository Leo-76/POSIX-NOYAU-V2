#include "common.h"
int main(int argc, char **argv) {
    prog = "nohup";
    if (argc > 1 && !strcmp(argv[1], "--")) argv++, argc--;
    if (argc < 2) die(127, "missing operand");
    signal(SIGHUP, SIG_IGN);
    if (isatty(1)) {
        int fd = open("nohup.out", O_WRONLY | O_CREAT | O_APPEND, 0600);
        char path[PATH_MAX] = "nohup.out";
        if (fd < 0 && getenv("HOME")) { snprintf(path, sizeof path, "%s/nohup.out", getenv("HOME")); fd = open(path, O_WRONLY | O_CREAT | O_APPEND, 0600); }
        if (fd < 0) die(127, "cannot open nohup.out: %s", strerror(errno));
        fprintf(stderr, "nohup: appending output to %s\n", path);
        dup2(fd, 1); close(fd);
    }
    if (isatty(2)) dup2(1, 2);
    execvp(argv[1], argv + 1);
    die(errno == ENOENT ? 127 : 126, "%s: %s", argv[1], strerror(errno));
}
