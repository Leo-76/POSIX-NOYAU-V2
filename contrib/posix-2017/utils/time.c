/* time: run a command and report elapsed, user and system time. */
#include "common.h"
#include <sys/times.h>
int main(int argc, char **argv) {
    prog = "time";
    int i = 1;
    if (i < argc && !strcmp(argv[i], "-p")) i++;
    if (i < argc && !strcmp(argv[i], "--")) i++;
    if (i >= argc) die(1, "usage: time [-p] utility [argument...]");
    struct timespec a, b;
    clock_gettime(CLOCK_MONOTONIC, &a);
    pid_t p = fork();
    if (p < 0) die(126, "cannot fork");
    if (!p) { execvp(argv[i], argv + i); warn(argv[i]); _exit(errno == ENOENT ? 127 : 126); }
    signal(SIGINT, SIG_IGN); signal(SIGQUIT, SIG_IGN);
    int st;
    while (waitpid(p, &st, 0) < 0 && errno == EINTR) {}
    clock_gettime(CLOCK_MONOTONIC, &b);
    struct tms t; times(&t);
    double hz = (double)sysconf(_SC_CLK_TCK);
    fprintf(stderr, "real %.2f\nuser %.2f\nsys %.2f\n", (double)(b.tv_sec - a.tv_sec) + (double)(b.tv_nsec - a.tv_nsec) / 1e9, (double)t.tms_cutime / hz, (double)t.tms_cstime / hz);
    return WIFSIGNALED(st) ? 128 + WTERMSIG(st) : WEXITSTATUS(st);
}
