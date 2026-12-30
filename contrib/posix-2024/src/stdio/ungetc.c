/* ungetc - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include "internal.h"

int px_ungetc(int c, px_FILE *f)
{
    px_flockfile(f);
    c = px_io_unget(f, c);
    px_funlockfile(f);
    return c;
}
