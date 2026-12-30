/* dup3 - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <sys/syscall.h>
#include <unistd.h>

int px_dup3(int fd, int to, int flags)
{
    return syscall(SYS_dup3, fd, to, flags);
}
