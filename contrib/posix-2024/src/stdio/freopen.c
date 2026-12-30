/* freopen - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include "internal.h"

/* A null path (mode change) is not supported. */
px_FILE *px_freopen(const char *restrict path, const char *restrict mode, px_FILE *restrict f)
{
    unsigned flags;
    int oflags, fd;

    px_flockfile(f);
    px_io_flush(f);
    if (f->close != NULL)
        f->close(f);
    if (path == NULL) {
        errno = EBADF;
        goto fail;
    }
    if (px_io_mode(mode, &flags, &oflags) != 0 || (fd = open(path, oflags, 0666)) < 0)
        goto fail;
    f->rpos = f->rlen = f->wlen = 0;
    f->nunget = 0;
    f->flags = (f->flags & (PX_F_STATIC | PX_F_MYBUF | PX_F_NONE)) | flags;
    px_io_use_fd(f, fd);
    px_funlockfile(f);
    return f;

fail:
    f->flags &= PX_F_STATIC | PX_F_MYBUF;
    f->fd = -1;
    f->close = NULL;
    px_funlockfile(f);
    return NULL;
}
