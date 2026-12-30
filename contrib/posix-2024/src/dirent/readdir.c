/* readdir - POSIX.1-2024, <dirent.h> */
#include "px_dirent.h"
#include "dir.h"

struct dirent *px_readdir(px_DIR *d)
{
    struct dirent *e;

    if (d->pos >= d->len) {
        ssize_t got = px_posix_getdents(d->fd, d->buf, sizeof d->buf, 0);

        if (got <= 0)
            return NULL;
        d->pos = 0;
        d->len = (size_t)got;
    }
    e = (struct dirent *)(d->buf + d->pos);
    d->pos += e->d_reclen;
    d->tell = e->d_off;
    return e;
}
