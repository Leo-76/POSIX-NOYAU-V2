/* utimensat - POSIX.1-2024, <sys/stat.h> */
#include "px_stat.h"
#include <sys/syscall.h>
#include <unistd.h>
#include <fcntl.h>
#include <stddef.h>
#include <sys/stat.h>

int px_utimensat(int fd, const char *path, const struct timespec times[2], int flag)
{
    return syscall(SYS_utimensat, fd, path, times, flag);
}
