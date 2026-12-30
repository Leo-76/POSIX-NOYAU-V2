#include "apue.h"

int ptym_open(char *pts_name, size_t pts_namesz)
{
    int fdm = posix_openpt(O_RDWR | O_NOCTTY);
    if (fdm < 0)
        return -1;
    int e;
    if (grantpt(fdm) < 0 || unlockpt(fdm) < 0)
        goto fail;
    e = ptsname_r(fdm, pts_name, pts_namesz);
    if (e != 0) {
        errno = e;
        goto fail;
    }
    return fdm;
fail:
    e = errno;
    close(fdm);
    errno = e;
    return -1;
}

int ptys_open(const char *pts_name) { return open(pts_name, O_RDWR); }

/*
 * Fork with the child as session leader on a new pseudo terminal. The slave
 * is opened after setsid(), which makes it the controlling terminal.
 */
pid_t pty_fork(int *ptrfdm, char *slave_name, size_t slave_namesz,
               const struct termios *slave_termios, const struct winsize *slave_winsize)
{
    char name[64];
    int fdm = ptym_open(name, sizeof name);
    if (fdm < 0)
        err_sys("can't open master pty");
    if (slave_name != NULL)
        snprintf(slave_name, slave_namesz, "%s", name);

    pid_t pid = fork();
    if (pid < 0) {
        close(fdm);
        return -1;
    }
    if (pid == 0) {
        if (setsid() < 0)
            err_sys("setsid error");
        int fds = ptys_open(name);
        if (fds < 0)
            err_sys("can't open slave pty");
        close(fdm);
#ifdef TIOCSCTTY
        if (ioctl(fds, TIOCSCTTY, 0) < 0)
            err_sys("TIOCSCTTY error");
#endif
        if (slave_termios != NULL && tcsetattr(fds, TCSANOW, slave_termios) < 0)
            err_sys("tcsetattr error on slave pty");
        if (slave_winsize != NULL && ioctl(fds, TIOCSWINSZ, slave_winsize) < 0)
            err_sys("TIOCSWINSZ error on slave pty");
        if (dup2(fds, 0) != 0 || dup2(fds, 1) != 1 || dup2(fds, 2) != 2)
            err_sys("dup2 error");
        if (fds > 2)
            close(fds);
        return 0;
    }
    *ptrfdm = fdm;
    return pid;
}
