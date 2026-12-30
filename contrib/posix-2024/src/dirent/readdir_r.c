/* readdir_r - removed from POSIX.1-2024, kept for older programs. */
#include <errno.h>
#include <string.h>
#include "px_dirent.h"

int px_readdir_r(px_DIR *restrict d, struct dirent *restrict entry, struct dirent **restrict result)
{
    int saved = errno, error;
    struct dirent *e;

    errno = 0;
    e = px_readdir(d);
    error = errno;
    errno = saved;
    if (e != NULL)
        memcpy(entry, e, e->d_reclen);
    *result = e != NULL ? entry : NULL;
    return error;
}
