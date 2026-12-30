/* clearerr - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include "internal.h"

void px_clearerr(px_FILE *f)
{
    px_flockfile(f);
    f->flags &= ~(unsigned)(PX_F_EOF | PX_F_ERR);
    px_funlockfile(f);
}
