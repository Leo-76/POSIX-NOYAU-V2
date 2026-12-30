/* posix_fadvise - POSIX.1-2024, <fcntl.h> */
#include "px_fcntl.h"
#include <errno.h>
#include <sys/syscall.h>
#include <sys/types.h>
#include <unistd.h>

/* Returns the error number and leaves errno unchanged. */
int px_posix_fadvise(int fd, off_t offset, off_t len, int advice)
{
    int saved = errno, err;

    err = syscall(SYS_fadvise64, fd, offset, len, advice) == 0 ? 0 : errno;
    errno = saved;
    return err;
}
