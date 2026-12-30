/* posix_fallocate - POSIX.1-2024, <fcntl.h> */
#include "px_fcntl.h"
#include <errno.h>
#include <sys/syscall.h>
#include <sys/types.h>
#include <unistd.h>

int px_posix_fallocate(int fd, off_t offset, off_t len)
{
    int saved = errno, err;

    err = syscall(SYS_fallocate, fd, 0, offset, len) == 0 ? 0 : errno;
    errno = saved;
    return err;
}
