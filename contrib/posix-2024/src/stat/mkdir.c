/* mkdir - POSIX.1-2024, <sys/stat.h> */
#include "px_stat.h"
#include <fcntl.h>
#include <sys/stat.h>

int px_mkdir(const char *path, mode_t mode)
{
    return px_mkdirat(AT_FDCWD, path, mode);
}
