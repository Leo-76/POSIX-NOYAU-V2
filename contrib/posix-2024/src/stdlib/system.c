/* system - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include <errno.h>
#include <pthread.h>
#include <signal.h>
#include <stddef.h>
#include <sys/wait.h>
#include <unistd.h>

extern char **environ;

int px_system(const char *command)
{
    struct sigaction ignore = {.sa_handler = SIG_IGN}, old_int, old_quit;
    sigset_t chld, old_mask;
    int status = -1, saved;
    pid_t pid;

    if (command == NULL)
        return access("/bin/sh", X_OK) == 0;

    sigemptyset(&ignore.sa_mask);
    sigemptyset(&chld);
    sigaddset(&chld, SIGCHLD);
    sigaction(SIGINT, &ignore, &old_int);
    sigaction(SIGQUIT, &ignore, &old_quit);
    pthread_sigmask(SIG_BLOCK, &chld, &old_mask);

    pid = fork();
    if (pid == 0) {
        sigaction(SIGINT, &old_int, NULL);
        sigaction(SIGQUIT, &old_quit, NULL);
        pthread_sigmask(SIG_SETMASK, &old_mask, NULL);
        execle("/bin/sh", "sh", "-c", "--", command, (char *)NULL, environ);
        _exit(127);
    }
    if (pid > 0)
        while (waitpid(pid, &status, 0) < 0)
            if (errno != EINTR) {
                status = -1;
                break;
            }

    saved = errno;
    sigaction(SIGINT, &old_int, NULL);
    sigaction(SIGQUIT, &old_quit, NULL);
    pthread_sigmask(SIG_SETMASK, &old_mask, NULL);
    errno = saved;
    return status;
}
