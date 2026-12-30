/* symlinkat - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <sys/syscall.h>
#include <unistd.h>

int px_symlinkat(const char *target, int fd, const char *path)
{
    return syscall(SYS_symlinkat, target, fd, path);
}
