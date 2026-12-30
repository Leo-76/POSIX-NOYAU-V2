/* vasprintf - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include <stdlib.h>
#include "internal.h"

int px_vasprintf(char **restrict out, const char *restrict fmt, va_list ap)
{
    va_list copy;
    int n;
    char *s;

    va_copy(copy, ap);
    n = px_vsnprintf(NULL, 0, fmt, copy);
    va_end(copy);
    if (n < 0 || (s = malloc((size_t)n + 1)) == NULL)
        return -1;
    px_vsnprintf(s, (size_t)n + 1, fmt, ap);
    *out = s;
    return n;
}
