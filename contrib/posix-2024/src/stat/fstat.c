/* fstat - POSIX.1-2024, <sys/stat.h> */
#include "px_stat.h"
#include <fcntl.h>
#include <sys/stat.h>

int px_fstat(int fd, struct stat *st)
{
    return px_fstatat(fd, "", st, AT_EMPTY_PATH);
}
