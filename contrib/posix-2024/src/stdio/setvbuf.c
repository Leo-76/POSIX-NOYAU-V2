/* setvbuf - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include <stdlib.h>
#include "internal.h"

/* Call before any input or output on the stream. */
int px_setvbuf(px_FILE *restrict f, char *restrict buf, int type, size_t size)
{
    if (type != _IOFBF && type != _IOLBF && type != _IONBF)
        return -1;
    px_flockfile(f);
    px_io_flush(f);
    if (f->flags & PX_F_MYBUF)
        free(f->buf);
    f->flags &= ~(unsigned)(PX_F_MYBUF | PX_F_LINE | PX_F_NONE | PX_F_TTYCHECK);
    f->buf = NULL;
    f->rpos = f->rlen = 0;
    if (type == _IONBF) {
        f->flags |= PX_F_NONE;
    } else {
        if (type == _IOLBF)
            f->flags |= PX_F_LINE;
        if (buf != NULL && size > 0) {
            f->buf = (unsigned char *)buf;
            f->cap = size;
        }
    }
    px_funlockfile(f);
    return 0;
}
