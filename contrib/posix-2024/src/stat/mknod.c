/* mknod - POSIX.1-2024, <sys/stat.h> */
#include "px_stat.h"
#include <fcntl.h>
#include <sys/stat.h>

int px_mknod(const char *path, mode_t mode, dev_t dev)
{
    return px_mknodat(AT_FDCWD, path, mode, dev);
}
