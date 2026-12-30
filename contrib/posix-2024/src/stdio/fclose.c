/* fclose - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include <stdlib.h>
#include "internal.h"

int px_fclose(px_FILE *f)
{
    int result = 0;

    px_flockfile(f);
    if (px_io_flush(f) != 0)
        result = EOF;
    if (f->close != NULL && f->close(f) != 0)
        result = EOF;
    if (f->flags & PX_F_MYBUF)
        free(f->buf);
    px_io_unlink(f);
    px_funlockfile(f);
    if (f->flags & PX_F_STATIC) {
        f->flags = PX_F_STATIC;
        f->buf = NULL;
        f->fd = -1;
        f->close = NULL;
        f->rpos = f->rlen = f->wlen = 0;
        f->nunget = 0;
    } else {
        pthread_mutex_destroy(&f->lock);
        free(f);
    }
    return result;
}
