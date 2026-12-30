/* closedir - POSIX.1-2024, <dirent.h> */
#include "px_dirent.h"
#include <stdlib.h>
#include <unistd.h>
#include "dir.h"

int px_closedir(px_DIR *d)
{
    int fd = d->fd;

    free(d);
    return close(fd);
}
