/* fsync - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <sys/syscall.h>
#include <unistd.h>

int px_fsync(int fd)
{
    return syscall(SYS_fsync, fd);
}
