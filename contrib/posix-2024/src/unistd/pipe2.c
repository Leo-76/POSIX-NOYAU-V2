/* pipe2 - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <sys/syscall.h>
#include <unistd.h>

int px_pipe2(int fd[2], int flags)
{
    return syscall(SYS_pipe2, fd, flags);
}
