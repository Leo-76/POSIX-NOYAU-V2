/* Ex. 19.8 and 19.9: signals and window size through the master side */
#include "apue.h"
/* The program re-executes itself as the slave: ex19_9 slave */
static void on_term(int s) { ssize_t r = write(1, "slave: SIGTERM\n", 15); (void)r; }
static void on_winch(int s)
{
    struct winsize w;
    ioctl(0, TIOCGWINSZ, &w);
    char b[64];
    int n = snprintf(b, sizeof b, "slave: SIGWINCH %ux%u\n", w.ws_row, w.ws_col);
    ssize_t r = write(1, b, n);
    (void)r;
}
static void expect(int fdm, const char *want)
{
    static char got[1024];
    static size_t len;
    while (strstr(got, want) == NULL) {
        ssize_t n = read(fdm, got + len, sizeof got - 1 - len);
        if (n <= 0) err_quit("slave closed before: %s", want);
        len += n;
        got[len] = 0;
    }
    printf("parent read: %s\n", want);
}
int main(int argc, char *argv[])
{
    if (argc > 1) {
        signal_restart(SIGTERM, on_term);
        signal_restart(SIGWINCH, on_winch);
        ssize_t r = write(1, "slave: ready\n", 13);
        (void)r;
        for (;;) pause();
    }
    int fdm;
    pid_t pid = pty_fork(&fdm, NULL, 0, NULL, NULL);
    if (pid < 0) err_sys("pty_fork");
    if (pid == 0) {
        execl("/proc/self/exe", argv[0], "slave", (char *)0);
        err_sys("exec");
    }
    expect(fdm, "ready");
    /* Linux TIOCSIG only accepts SIGINT, SIGQUIT and SIGTSTP: signal the group */
    pid_t group = tcgetpgrp(fdm);
    if (group <= 0 || kill(-group, SIGTERM) < 0) err_sys("signal the slave group");
    expect(fdm, "SIGTERM");
    struct winsize w = { .ws_row = 40, .ws_col = 100 };
    if (ioctl(fdm, TIOCSWINSZ, &w) < 0) err_sys("TIOCSWINSZ");
    expect(fdm, "SIGWINCH 40x100");
    close(fdm);                      /* what happens to the slave when we go */
    int status;
    if (waitpid(pid, &status, 0) < 0) err_sys("waitpid");
    printf("after closing the master: ");
    pr_exit(status);
    return 0;
}
