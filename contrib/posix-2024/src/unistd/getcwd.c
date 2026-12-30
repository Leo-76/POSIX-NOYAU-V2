/* getcwd - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <errno.h>
#include <sys/syscall.h>
#include <unistd.h>

char *px_getcwd(char *buf, size_t size)
{
    if (buf == NULL || size == 0) {
        errno = EINVAL;
        return NULL;
    }
    return syscall(SYS_getcwd, buf, size) < 0 ? NULL : buf;
}
