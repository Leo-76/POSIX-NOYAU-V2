/* stat - POSIX.1-2024, <sys/stat.h> */
#include "px_stat.h"
#include <fcntl.h>
#include <sys/stat.h>

int px_stat(const char *restrict path, struct stat *restrict st)
{
    return px_fstatat(AT_FDCWD, path, st, 0);
}
