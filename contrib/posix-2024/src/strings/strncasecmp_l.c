/* strncasecmp_l - POSIX.1-2024, <strings.h> */
#include "px_strings.h"

int px_strncasecmp_l(const char *a, const char *b, size_t n, locale_t loc)
{
    (void)loc;
    return px_strncasecmp(a, b, n);
}
