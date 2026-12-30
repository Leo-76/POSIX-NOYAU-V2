/* fstatat - POSIX.1-2024, <sys/stat.h> */
#include "px_stat.h"
#include <sys/syscall.h>
#include <unistd.h>
#include <fcntl.h>
#include <stddef.h>
#include <sys/stat.h>

int px_fstatat(int fd, const char *restrict path, struct stat *restrict st, int flag)
{
    return syscall(SYS_newfstatat, fd, path, st, flag);
}
