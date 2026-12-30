/* fgetc - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include "internal.h"

int px_fgetc(px_FILE *f)
{
    int c;

    px_flockfile(f);
    c = px_io_getc(f);
    px_funlockfile(f);
    return c;
}
