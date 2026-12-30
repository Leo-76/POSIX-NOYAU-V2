/* linkat - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <sys/syscall.h>
#include <unistd.h>

int px_linkat(int fd1, const char *p1, int fd2, const char *p2, int flag)
{
    return syscall(SYS_linkat, fd1, p1, fd2, p2, flag);
}
