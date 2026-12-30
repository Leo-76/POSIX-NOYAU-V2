/* mkfifoat - POSIX.1-2024, <sys/stat.h> */
#include "px_stat.h"
#include <fcntl.h>
#include <sys/stat.h>

int px_mkfifoat(int fd, const char *path, mode_t mode)
{
    return px_mknodat(fd, path, mode | S_IFIFO, 0);
}
