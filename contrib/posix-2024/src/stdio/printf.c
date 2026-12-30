/* printf - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include "internal.h"

int px_printf(const char *restrict fmt, ...)
{
    va_list ap;
    int n;

    va_start(ap, fmt);
    n = px_vfprintf(px_stdout, fmt, ap);
    va_end(ap);
    return n;
}
