/* The child side of posix_spawn: only system calls between fork and exec. */
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <spawn.h>
#include <stdlib.h>
#include <string.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <unistd.h>
#include "action.h"

int px_spawn_add(px_posix_spawn_file_actions_t *a, struct px_spawn_action item, const char *path)
{
    if (path != NULL) {
        item.path = strdup(path);
        if (item.path == NULL)
            return ENOMEM;
    }
    if (a->used == a->size) {
        int size = a->size != 0 ? a->size * 2 : 8;
        struct px_spawn_action *list = realloc(a->list, (size_t)size * sizeof *list);

        if (list == NULL) {
            free(item.path);
            return ENOMEM;
        }
        a->list = list;
        a->size = size;
    }
    a->list[a->used++] = item;
    return 0;
}

static int apply_attributes(const px_posix_spawnattr_t *attr)
{
    short f = attr->flags;

    if (f & POSIX_SPAWN_SETSIGDEF) {
        struct sigaction dfl = {.sa_handler = SIG_DFL};

        for (int s = 1; s < _NSIG; s++)
            if (s != SIGKILL && s != SIGSTOP && sigismember(&attr->sigdefault, s) == 1)
                sigaction(s, &dfl, NULL);
    }
#ifdef POSIX_SPAWN_SETSID
    if ((f & POSIX_SPAWN_SETSID) && syscall(SYS_setsid) < 0)
        return -1;
#endif
    if ((f & POSIX_SPAWN_SETPGROUP) && syscall(SYS_setpgid, 0, attr->pgroup) != 0)
        return -1;
    if (f & POSIX_SPAWN_SETSCHEDULER) {
        if (syscall(SYS_sched_setscheduler, 0, attr->schedpolicy, &attr->schedparam) < 0)
            return -1;
    } else if ((f & POSIX_SPAWN_SETSCHEDPARAM) && syscall(SYS_sched_setparam, 0, &attr->schedparam) != 0) {
        return -1;
    }
    if ((f & POSIX_SPAWN_RESETIDS)
        && (syscall(SYS_setresgid, -1, getgid(), -1) != 0 || syscall(SYS_setresuid, -1, getuid(), -1) != 0))
        return -1;
    return 0;
}

static int apply_actions(const px_posix_spawn_file_actions_t *a, int *report)
{
    for (int i = 0; a != NULL && i < a->used; i++) {
        const struct px_spawn_action *x = &a->list[i];
        int fd;

        /* keep the error pipe out of the way of the requested descriptors */
        if (x->fd == *report || x->fd2 == *report) {
            fd = fcntl(*report, F_DUPFD_CLOEXEC, 3);
            if (fd < 0)
                return -1;
            close(*report);
            *report = fd;
        }
        switch (x->kind) {
        case PX_SPAWN_CLOSE:
            close(x->fd);               /* already closed is not an error */
            break;
        case PX_SPAWN_DUP2:
            if (x->fd == x->fd2) {      /* clear close-on-exec */
                int flags = fcntl(x->fd, F_GETFD);

                if (flags < 0 || fcntl(x->fd, F_SETFD, flags & ~FD_CLOEXEC) != 0)
                    return -1;
            } else if (dup2(x->fd, x->fd2) < 0) {
                return -1;
            }
            break;
        case PX_SPAWN_OPEN:
            close(x->fd);
            fd = open(x->path, x->oflag, x->mode);
            if (fd < 0)
                return -1;
            if (fd != x->fd) {
                if (dup2(fd, x->fd) < 0)
                    return -1;
                close(fd);
            }
            break;
        case PX_SPAWN_CHDIR:
            if (chdir(x->path) != 0)
                return -1;
            break;
        case PX_SPAWN_FCHDIR:
            if (fchdir(x->fd) != 0)
                return -1;
            break;
        }
    }
    return 0;
}

static void execute(const char *file, int search, const char *path, char *const argv[], char *const envp[])
{
    char full[PATH_MAX];
    size_t len = strlen(file);
    int denied = 0;

    if (!search || strchr(file, '/') != NULL) {
        execve(file, argv, envp);
        return;
    }
    if (len == 0) {
        errno = ENOENT;
        return;
    }
    for (const char *p = path;; p++) {
        const char *end = strchrnul(p, ':');
        size_t dir = (size_t)(end - p);

        if (dir + len + 2 <= sizeof full) {
            memcpy(full, p, dir);
            if (dir != 0)
                full[dir++] = '/';
            memcpy(full + dir, file, len + 1);
            execve(full, argv, envp);
            if (errno == EACCES)
                denied = 1;
            else if (errno != ENOENT && errno != ENOTDIR)
                return;
        }
        if (*end == '\0')
            break;
        p = end;
    }
    errno = denied ? EACCES : ENOENT;
}

int px_spawn_run(pid_t *pid, const char *file, int search, const px_posix_spawn_file_actions_t *actions,
                 const px_posix_spawnattr_t *attr, char *const argv[], char *const envp[])
{
    const char *path = getenv("PATH");
    int fds[2], saved = errno, error = 0;
    sigset_t all, old;
    long child;

    if (path == NULL)
        path = "/bin:/usr/bin";
    if (pipe2(fds, O_CLOEXEC) != 0) {
        error = errno;
        errno = saved;
        return error;
    }
    sigfillset(&all);
    sigprocmask(SIG_BLOCK, &all, &old);     /* no handler may run in the child */
    child = syscall(SYS_fork);
    if (child == 0) {
        int report = fds[1];
        const sigset_t *mask = &old;

        close(fds[0]);
        for (int s = 1; s < _NSIG; s++) {   /* caught signals revert to default */
            struct sigaction sa;

            if (sigaction(s, NULL, &sa) == 0 && sa.sa_handler != SIG_DFL && sa.sa_handler != SIG_IGN) {
                sa.sa_handler = SIG_DFL;
                sa.sa_flags = 0;
                sigaction(s, &sa, NULL);
            }
        }
        if ((attr == NULL || apply_attributes(attr) == 0) && apply_actions(actions, &report) == 0) {
            if (attr != NULL && (attr->flags & POSIX_SPAWN_SETSIGMASK))
                mask = &attr->sigmask;
            sigprocmask(SIG_SETMASK, mask, NULL);
            execute(file, search, path, argv, envp);
        }
        error = errno;
        if (write(report, &error, sizeof error) < 0)
            error = 0;
        _exit(127);
    }
    if (child < 0)
        error = errno;
    sigprocmask(SIG_SETMASK, &old, NULL);
    close(fds[1]);
    if (child > 0) {
        ssize_t n;

        do
            n = read(fds[0], &error, sizeof error);
        while (n < 0 && errno == EINTR);
        if (n != sizeof error)
            error = 0;                          /* exec closed the pipe */
        if (error != 0)
            waitpid((pid_t)child, NULL, 0);
        else if (pid != NULL)
            *pid = (pid_t)child;
    }
    close(fds[0]);
    errno = saved;
    return error;
}
