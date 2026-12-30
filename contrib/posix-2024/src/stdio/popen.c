/* popen - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include <fcntl.h>
#include <spawn.h>
#include <unistd.h>
#include <string.h>
#include "internal.h"

extern char **environ;

px_FILE *px_popen(const char *command, const char *mode)
{
    int fd[2], reading = mode[0] == 'r', mine, theirs, target, err;
    posix_spawn_file_actions_t actions;
    char *argv[] = {"sh", "-c", "--", (char *)command, NULL};
    px_FILE *f;
    pid_t pid;

    if (mode[0] != 'r' && mode[0] != 'w') {
        errno = EINVAL;
        return NULL;
    }
    if (pipe2(fd, O_CLOEXEC) != 0)
        return NULL;
    mine = fd[reading ? 0 : 1];
    theirs = fd[reading ? 1 : 0];
    target = reading ? 1 : 0;
    f = px_fdopen(mine, reading ? "r" : "w");
    if (f == NULL) {
        close(mine);
        close(theirs);
        return NULL;
    }
    posix_spawn_file_actions_init(&actions);
    /* dup2 onto itself also clears close-on-exec in the child */
    posix_spawn_file_actions_adddup2(&actions, theirs, target);
    err = posix_spawn(&pid, "/bin/sh", &actions, NULL, argv, environ);
    posix_spawn_file_actions_destroy(&actions);
    close(theirs);
    if (err != 0) {
        px_fclose(f);
        errno = err;
        return NULL;
    }
    if (strchr(mode, 'e') == NULL)
        fcntl(mine, F_SETFD, 0);
    f->pid = pid;
    return f;
}
