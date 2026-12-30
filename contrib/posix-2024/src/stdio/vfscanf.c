/* vfscanf - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include "internal.h"

int px_vfscanf(px_FILE *restrict f, const char *restrict fmt, va_list ap)
{
    int n;

    px_flockfile(f);
    n = px_scan(f, fmt, ap);
    px_funlockfile(f);
    return n;
}
