/* vsprintf - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include <limits.h>
#include "internal.h"

int px_vsprintf(char *restrict s, const char *restrict fmt, va_list ap)
{
    return px_vsnprintf(s, INT_MAX, fmt, ap);
}
