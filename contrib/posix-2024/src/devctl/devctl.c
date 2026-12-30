/* posix_devctl - POSIX.1-2024, <devctl.h>, over ioctl. */
#include <errno.h>
#include <sys/ioctl.h>
#include "px_devctl.h"

/* Returns an error number; *info receives the driver's result. */
int px_posix_devctl(int fd, int command, void *restrict data, size_t size, int *restrict info)
{
    int saved = errno, r, error;

    (void)size;                     /* Linux encodes sizes in the command */
    r = ioctl(fd, (unsigned long)command, data);
    error = r < 0 ? errno : 0;
    errno = saved;
    if (info != NULL && r >= 0)
        *info = r;
    return error;
}
