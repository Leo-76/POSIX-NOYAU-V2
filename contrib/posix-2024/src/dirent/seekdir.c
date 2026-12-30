/* seekdir - POSIX.1-2024, <dirent.h> */
#include "px_dirent.h"
#include <unistd.h>
#include "dir.h"

void px_seekdir(px_DIR *d, long loc)
{
    lseek(d->fd, loc, SEEK_SET);
    d->pos = d->len = 0;
    d->tell = loc;
}
