/* Record a terminal session: the use of pty described in section 19.6. */
#include "apue.h"
#include <poll.h>

static void stamp(int fd, const char *what)
{
    char when[64], line[128];
    time_t t = time(NULL);
    strftime(when, sizeof when, "%Y-%m-%d %H:%M:%S %z", localtime(&t));
    int n = snprintf(line, sizeof line, "Script %s on %s\n", what, when);
    if (writen(fd, line, n) != n)
        err_sys("write error");
}

int main(int argc, char *argv[])
{
    const char *out = argc > 1 ? argv[1] : "typescript";
    const char *shell = getenv("SHELL") ? getenv("SHELL") : "/bin/sh";
    int log = open(out, O_WRONLY | O_CREAT | O_TRUNC, FILE_MODE);
    if (log < 0)
        err_sys("can't open %s", out);

    struct termios t;
    struct winsize w;
    int tty = isatty(0), fdm;
    if (tty && (tcgetattr(0, &t) < 0 || ioctl(0, TIOCGWINSZ, &w) < 0))
        err_sys("can't read terminal settings");
    pid_t pid = pty_fork(&fdm, NULL, 0, tty ? &t : NULL, tty ? &w : NULL);
    if (pid < 0)
        err_sys("fork error");
    if (pid == 0) {
        execl(shell, shell, "-i", (char *)0);
        err_sys("can't execute %s", shell);
    }
    stamp(log, "started");
    fprintf(stderr, "Script started, file is %s\n", out);
    if (tty) {
        if (tty_raw(0) < 0)
            err_sys("tty_raw error");
        atexit(tty_atexit);
    }
    struct pollfd p[2] = { { 0, POLLIN, 0 }, { fdm, POLLIN, 0 } };
    char buf[1024];
    for (;;) {
        if (poll(p, 2, -1) < 0) {
            if (errno == EINTR)
                continue;
            err_sys("poll error");
        }
        if (p[0].revents) {
            ssize_t n = read(0, buf, sizeof buf);
            if (n <= 0) {
                char eof = 4;       /* pass end of file on to the shell */
                writen(fdm, &eof, 1);
                p[0].fd = -1;
            } else if (writen(fdm, buf, n) != n) {
                break;
            }
        }
        if (p[1].revents) {
            ssize_t n = read(fdm, buf, sizeof buf);
            if (n <= 0)
                break;
            if (writen(1, buf, n) != n || writen(log, buf, n) != n)
                err_sys("write error");
        }
    }
    waitpid(pid, NULL, 0);
    tty_atexit();
    stamp(log, "done");
    fprintf(stderr, "Script done, file is %s\n", out);
    return 0;
}
