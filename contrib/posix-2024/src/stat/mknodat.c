/* mknodat - POSIX.1-2024, <sys/stat.h> */
#include "px_stat.h"
#include <sys/syscall.h>
#include <unistd.h>
#include <fcntl.h>
#include <stddef.h>
#include <sys/stat.h>

int px_mknodat(int fd, const char *path, mode_t mode, dev_t dev)
{
    return syscall(SYS_mknodat, fd, path, mode, dev);
}
