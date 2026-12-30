/* renameat - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include <unistd.h>
#include <sys/syscall.h>
#include "internal.h"

int px_renameat(int fd1, const char *from, int fd2, const char *to)
{
    return (int)syscall(SYS_renameat2, fd1, from, fd2, to, 0);
}
