/* unlinkat - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <sys/syscall.h>
#include <unistd.h>

int px_unlinkat(int fd, const char *path, int flag)
{
    return syscall(SYS_unlinkat, fd, path, flag);
}
