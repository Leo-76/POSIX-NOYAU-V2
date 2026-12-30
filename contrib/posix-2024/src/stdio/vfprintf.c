/* vfprintf - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include "internal.h"

static int to_stream(void *ctx, const char *s, size_t n)
{
    return px_io_write(ctx, s, n) != n;
}

int px_vfprintf(px_FILE *restrict f, const char *restrict fmt, va_list ap)
{
    int result, unbuffered;

    px_flockfile(f);
    /* gather the output of an unbuffered stream into one write */
    unbuffered = (f->flags & PX_F_NONE) && f->wlen == 0;
    if (unbuffered) {
        unsigned char tmp[512], *old = f->buf;
        size_t cap = f->cap;

        f->buf = tmp;
        f->cap = sizeof tmp;
        f->flags &= ~(unsigned)PX_F_NONE;
        result = px_format(to_stream, f, fmt, ap);
        if (px_io_flush(f) != 0)
            result = -1;
        f->buf = old;
        f->cap = cap;
        f->flags |= PX_F_NONE;
    } else {
        result = px_format(to_stream, f, fmt, ap);
    }
    px_funlockfile(f);
    return result;
}
