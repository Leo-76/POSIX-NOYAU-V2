/* ttyname_r - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <errno.h>
#include <stdio.h>

int px_ttyname_r(int fd, char *buf, size_t size)
{
    char link[32];
    int saved = errno;
    ssize_t n;

    if (!px_isatty(fd)) {
        int err = errno;

        errno = saved;
        return err;
    }
    if (size == 0)
        return ERANGE;
    snprintf(link, sizeof link, "/proc/self/fd/%d", fd);
    n = px_readlink(link, buf, size);
    if (n < 0)
        return errno;
    if ((size_t)n >= size)
        return ERANGE;
    buf[n] = '\0';
    return 0;
}
