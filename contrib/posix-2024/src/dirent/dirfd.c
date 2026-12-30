/* dirfd - POSIX.1-2024, <dirent.h> */
#include "px_dirent.h"
#include "dir.h"

int px_dirfd(px_DIR *d)
{
    return d->fd;
}
