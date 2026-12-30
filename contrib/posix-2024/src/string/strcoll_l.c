/* strcoll_l - POSIX.1-2024, <string.h> */
#include "px_string.h"

/* C/POSIX locale only: the locale argument is ignored. */
int px_strcoll_l(const char *a, const char *b, locale_t loc)
{
    (void)loc;
    return px_strcmp(a, b);
}
