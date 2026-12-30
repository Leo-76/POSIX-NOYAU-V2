/* faccessat - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <sys/syscall.h>
#include <unistd.h>

int px_faccessat(int fd, const char *path, int mode, int flag)
{
    return syscall(SYS_faccessat2, fd, path, mode, flag);
}
