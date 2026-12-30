/* utimes - POSIX.1-2024, <sys/...> */
#include "px_system.h"
#include <errno.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/time.h>
#include <time.h>

int px_utimes(const char *path, const struct timeval times[2])
{
    struct timespec ts[2];

    if (times == NULL)
        return (int)syscall(SYS_utimensat, AT_FDCWD, path, NULL, 0);
    for (int i = 0; i < 2; i++) {
        if (times[i].tv_usec < 0 || times[i].tv_usec >= 1000000) {
            errno = EINVAL;
            return -1;
        }
        ts[i] = (struct timespec){times[i].tv_sec, times[i].tv_usec * 1000};
    }
    return (int)syscall(SYS_utimensat, AT_FDCWD, path, ts, 0);
}
