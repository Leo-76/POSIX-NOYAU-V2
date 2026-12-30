/* vscanf - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include "internal.h"

int px_vscanf(const char *restrict fmt, va_list ap)
{
    return px_vfscanf(px_stdin, fmt, ap);
}
