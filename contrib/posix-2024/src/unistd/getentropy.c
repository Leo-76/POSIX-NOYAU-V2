/* getentropy - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <errno.h>
#include <sys/syscall.h>
#include <unistd.h>

int px_getentropy(void *buf, size_t n)
{
    char *p = buf;

    if (n > 256) {
        errno = EINVAL;
        return -1;
    }
    while (n > 0) {
        long got = syscall(SYS_getrandom, p, n, 0);

        if (got < 0 && errno != EINTR)
            return -1;
        if (got > 0) {
            p += got;
            n -= (size_t)got;
        }
    }
    return 0;
}
