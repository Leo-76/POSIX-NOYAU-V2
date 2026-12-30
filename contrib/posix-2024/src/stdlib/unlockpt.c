/* unlockpt - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include <errno.h>
#include <sys/ioctl.h>

int px_unlockpt(int fd)
{
    int unlock = 0;

    if (ioctl(fd, TIOCSPTLCK, &unlock) != 0) {
        if (errno != EBADF)
            errno = EINVAL;
        return -1;
    }
    return 0;
}
