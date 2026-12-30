/* rewind - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include "internal.h"

void px_rewind(px_FILE *f)
{
    px_flockfile(f);
    px_io_seek(f, 0, SEEK_SET);
    f->flags &= ~(unsigned)PX_F_ERR;
    px_funlockfile(f);
}
