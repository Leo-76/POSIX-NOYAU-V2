/* lseek - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <sys/syscall.h>
#include <unistd.h>

off_t px_lseek(int fd, off_t off, int whence)
{
    return (off_t)syscall(SYS_lseek, fd, off, whence);
}
