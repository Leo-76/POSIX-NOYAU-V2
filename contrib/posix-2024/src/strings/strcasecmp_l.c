/* strcasecmp_l - POSIX.1-2024, <strings.h> */
#include "px_strings.h"

int px_strcasecmp_l(const char *a, const char *b, locale_t loc)
{
    (void)loc;
    return px_strcasecmp(a, b);
}
