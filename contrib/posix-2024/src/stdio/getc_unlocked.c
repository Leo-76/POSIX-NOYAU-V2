/* getc_unlocked - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include "internal.h"

int px_getc_unlocked(px_FILE *f)
{
    return px_io_getc(f);
}
