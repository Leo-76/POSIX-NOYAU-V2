/* lockf - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include "../../include/px_fcntl.h"

int px_lockf(int fd, int function, off_t size)
{
    struct flock l = {.l_type = F_WRLCK, .l_whence = SEEK_CUR, .l_len = size};

    switch (function) {
    case F_LOCK:
        return px_fcntl(fd, F_SETLKW, &l);
    case F_TLOCK:
        return px_fcntl(fd, F_SETLK, &l);
    case F_ULOCK:
        l.l_type = F_UNLCK;
        return px_fcntl(fd, F_SETLK, &l);
    case F_TEST:
        if (px_fcntl(fd, F_GETLK, &l) != 0)
            return -1;
        if (l.l_type == F_UNLCK || l.l_pid == getpid())
            return 0;
        errno = EACCES;
        return -1;
    default:
        errno = EINVAL;
        return -1;
    }
}
