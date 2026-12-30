/* umask - POSIX.1-2024, <sys/stat.h> */
#include "px_stat.h"
#include <sys/syscall.h>
#include <unistd.h>
#include <fcntl.h>
#include <stddef.h>
#include <sys/stat.h>

mode_t px_umask(mode_t mask)
{
    return (mode_t)syscall(SYS_umask, mask);
}
