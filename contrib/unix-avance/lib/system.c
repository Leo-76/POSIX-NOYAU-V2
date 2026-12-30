/*
 * system() as POSIX requires it: SIGINT and SIGQUIT ignored and SIGCHLD
 * blocked in the caller while the command runs (Figures 8.22 and 10.28).
 */
#include "apue.h"

int apue_system(const char *cmd)
{
    if (cmd == NULL)
        return 1;
    struct sigaction ignore = { .sa_handler = SIG_IGN }, oint, oquit;
    sigset_t block, omask;
    sigemptyset(&ignore.sa_mask);
    if (sigaction(SIGINT, &ignore, &oint) < 0 || sigaction(SIGQUIT, &ignore, &oquit) < 0)
        return -1;
    sigemptyset(&block);
    sigaddset(&block, SIGCHLD);
    if (sigprocmask(SIG_BLOCK, &block, &omask) < 0)
        return -1;

    int status = -1;
    pid_t pid = fork();
    if (pid == 0) {
        sigaction(SIGINT, &oint, NULL);
        sigaction(SIGQUIT, &oquit, NULL);
        sigprocmask(SIG_SETMASK, &omask, NULL);
        execl("/bin/sh", "sh", "-c", cmd, (char *)0);
        _exit(127);
    } else if (pid > 0) {
        while (waitpid(pid, &status, 0) < 0)
            if (errno != EINTR) {
                status = -1;
                break;
            }
    }
    int e = errno;
    sigaction(SIGINT, &oint, NULL);
    sigaction(SIGQUIT, &oquit, NULL);
    sigprocmask(SIG_SETMASK, &omask, NULL);
    errno = e;
    return status;
}
