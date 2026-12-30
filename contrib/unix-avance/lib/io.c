#include "apue.h"

char *path_alloc(size_t *sizep)
{
    errno = 0;
    long max = pathconf("/", _PC_PATH_MAX);
    size_t size = max < 0 ? 4096 : (size_t)max + 1;
    char *p = malloc(size);
    if (p == NULL)
        err_sys("malloc error for pathname");
    if (sizep != NULL)
        *sizep = size;
    return p;
}

long open_max(void)
{
    errno = 0;
    long n = sysconf(_SC_OPEN_MAX);
    if (n < 0 || n == LONG_MAX) {
        if (n < 0 && errno != 0)
            err_sys("sysconf error for _SC_OPEN_MAX");
        n = 1024;
    }
    return n;
}

static void change_fl(int fd, int on, int off)
{
    int val = fcntl(fd, F_GETFL, 0);
    if (val < 0)
        err_sys("fcntl F_GETFL error");
    if (fcntl(fd, F_SETFL, (val | on) & ~off) < 0)
        err_sys("fcntl F_SETFL error");
}
void set_fl(int fd, int flags) { change_fl(fd, flags, 0); }
void clr_fl(int fd, int flags) { change_fl(fd, 0, flags); }

int set_cloexec(int fd)
{
    int val = fcntl(fd, F_GETFD, 0);
    return val < 0 ? -1 : fcntl(fd, F_SETFD, val | FD_CLOEXEC);
}

/* Transfer exactly n bytes unless end of file or an error stops us. */
ssize_t readn(int fd, void *buf, size_t n)
{
    size_t done = 0;
    while (done < n) {
        ssize_t r = read(fd, (char *)buf + done, n - done);
        if (r < 0) {
            if (errno == EINTR)
                continue;
            return done ? (ssize_t)done : -1;
        }
        if (r == 0)
            break;
        done += (size_t)r;
    }
    return (ssize_t)done;
}

ssize_t writen(int fd, const void *buf, size_t n)
{
    size_t done = 0;
    while (done < n) {
        ssize_t w = write(fd, (const char *)buf + done, n - done);
        if (w < 0) {
            if (errno == EINTR)
                continue;
            return done ? (ssize_t)done : -1;
        }
        if (w == 0)
            break;
        done += (size_t)w;
    }
    return (ssize_t)done;
}

int lock_reg(int fd, int cmd, int type, off_t offset, int whence, off_t len)
{
    struct flock fl = { .l_type = (short)type, .l_whence = (short)whence,
                        .l_start = offset, .l_len = len };
    return fcntl(fd, cmd, &fl);
}

pid_t lock_test(int fd, int type, off_t offset, int whence, off_t len)
{
    struct flock fl = { .l_type = (short)type, .l_whence = (short)whence,
                        .l_start = offset, .l_len = len };
    if (fcntl(fd, F_GETLK, &fl) < 0)
        err_sys("fcntl F_GETLK error");
    return fl.l_type == F_UNLCK ? 0 : fl.l_pid;
}

int lockfile(int fd)
{
    return lock_reg(fd, F_SETLK, F_WRLCK, 0, SEEK_SET, 0);
}
