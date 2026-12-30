/* grantpt - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include <errno.h>
#include <sys/ioctl.h>

/* Linux devpts already sets owner and mode: only check the descriptor. */
int px_grantpt(int fd)
{
    unsigned n;

    if (ioctl(fd, TIOCGPTN, &n) != 0) {
        if (errno != EBADF)
            errno = EINVAL;
        return -1;
    }
    return 0;
}
