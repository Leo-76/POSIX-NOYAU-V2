/* popen and pclose built on fork, pipe and exec (Figure 15.12). */
#include "apue.h"

static pid_t *childpid;     /* indexed by descriptor */
static long maxfd;

FILE *apue_popen(const char *cmd, const char *type)
{
    if ((type[0] != 'r' && type[0] != 'w') || type[1] != 0) {
        errno = EINVAL;
        return NULL;
    }
    if (childpid == NULL) {
        maxfd = open_max();
        if (maxfd > 65536)
            maxfd = 65536;
        childpid = calloc(maxfd, sizeof *childpid);
        if (childpid == NULL)
            return NULL;
    }
    int fd[2];
    if (pipe(fd) < 0)
        return NULL;
    if (fd[0] >= maxfd || fd[1] >= maxfd) {
        close(fd[0]);
        close(fd[1]);
        errno = EMFILE;
        return NULL;
    }
    int reading = type[0] == 'r';
    pid_t pid = fork();
    if (pid < 0) {
        close(fd[0]);
        close(fd[1]);
        return NULL;
    }
    if (pid == 0) {
        int child_end = fd[reading ? 1 : 0], target = reading ? STDOUT_FILENO : STDIN_FILENO;
        close(fd[reading ? 0 : 1]);
        if (child_end != target) {
            dup2(child_end, target);
            close(child_end);
        }
        for (long i = 0; i < maxfd; i++)    /* streams of earlier popens */
            if (childpid[i] > 0)
                close((int)i);
        execl("/bin/sh", "sh", "-c", cmd, (char *)0);
        _exit(127);
    }
    int mine = fd[reading ? 0 : 1];
    close(fd[reading ? 1 : 0]);
    FILE *fp = fdopen(mine, type);
    if (fp == NULL) {
        close(mine);
        return NULL;
    }
    childpid[mine] = pid;
    return fp;
}

int apue_pclose(FILE *fp)
{
    int fd = fileno(fp);
    if (childpid == NULL || fd < 0 || fd >= maxfd || childpid[fd] == 0) {
        errno = EINVAL;
        return -1;
    }
    pid_t pid = childpid[fd];
    childpid[fd] = 0;
    if (fclose(fp) == EOF)
        return -1;
    int status;
    while (waitpid(pid, &status, 0) < 0)
        if (errno != EINTR)
            return -1;
    return status;
}
