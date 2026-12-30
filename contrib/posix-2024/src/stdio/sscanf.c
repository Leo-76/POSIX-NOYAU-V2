/* sscanf - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include "internal.h"

int px_sscanf(const char *restrict s, const char *restrict fmt, ...)
{
    va_list ap;
    int n;

    va_start(ap, fmt);
    n = px_vsscanf(s, fmt, ap);
    va_end(ap);
    return n;
}
