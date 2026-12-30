/* strftime_l - POSIX.1-2024, <time.h> */
#include "px_time.h"

size_t px_strftime_l(char *restrict s, size_t max, const char *restrict fmt, const struct tm *restrict tm, locale_t loc)
{
    (void)loc;
    return px_strftime(s, max, fmt, tm);
}
