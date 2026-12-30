/* futimens - POSIX.1-2024, <sys/stat.h> */
#include "px_stat.h"
#include <sys/syscall.h>
#include <unistd.h>
#include <fcntl.h>
#include <stddef.h>
#include <sys/stat.h>

int px_futimens(int fd, const struct timespec times[2])
{
    return syscall(SYS_utimensat, fd, NULL, times, 0);
}
