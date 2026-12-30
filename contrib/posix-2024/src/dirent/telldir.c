/* telldir - POSIX.1-2024, <dirent.h> */
#include "px_dirent.h"
#include "dir.h"

long px_telldir(px_DIR *d)
{
    return (long)d->tell;
}
