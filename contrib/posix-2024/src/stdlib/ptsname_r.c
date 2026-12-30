/* ptsname_r - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include <errno.h>
#include <stdio.h>
#include <sys/ioctl.h>

int px_ptsname_r(int fd, char *buf, size_t size)
{
    int saved = errno;
    unsigned n;

    if (ioctl(fd, TIOCGPTN, &n) != 0) {
        int err = errno;

        errno = saved;
        return err;
    }
    if ((size_t)snprintf(buf, size, "/dev/pts/%u", n) >= size)
        return ERANGE;
    return 0;
}
