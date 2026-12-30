/* fflush - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include "internal.h"

int px_fflush(px_FILE *f)
{
    int result;

    if (f == NULL)
        return px_io_flush_all();
    px_flockfile(f);
    result = px_io_flush(f);
    /* a seekable input stream gives its unread bytes back */
    if ((f->rlen > f->rpos || f->nunget) && f->seek != NULL) {
        int saved = errno;
        off_t back = (off_t)(f->rlen - f->rpos) + f->nunget;

        if (f->seek(f, -back, SEEK_CUR) >= 0) {
            f->rpos = f->rlen = 0;
            f->nunget = 0;
        }
        errno = saved;
    }
    px_funlockfile(f);
    return result;
}
