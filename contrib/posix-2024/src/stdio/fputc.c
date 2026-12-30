/* fputc - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include "internal.h"

int px_fputc(int c, px_FILE *f)
{
    px_flockfile(f);
    c = px_putc_unlocked(c, f);
    px_funlockfile(f);
    return c;
}
