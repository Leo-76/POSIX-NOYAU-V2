/* fchmod - POSIX.1-2024, <sys/stat.h> */
#include "px_stat.h"
#include <sys/syscall.h>
#include <unistd.h>
#include <fcntl.h>
#include <stddef.h>
#include <sys/stat.h>

int px_fchmod(int fd, mode_t mode)
{
    return syscall(SYS_fchmod, fd, mode);
}
