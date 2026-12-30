/* putc - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include "internal.h"

int px_putc(int c, px_FILE *f)
{
    return px_fputc(c, f);
}
