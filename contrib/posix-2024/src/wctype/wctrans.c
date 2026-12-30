/* wctrans - POSIX.1-2024, <wctype.h> */
#include "px_wctype.h"
#include <errno.h>
#include <stdint.h>
#include <string.h>

wctrans_t px_wctrans(const char *charclass)
{
    static const int32_t handles[2] = {0, 0};

    if (strcmp(charclass, "tolower") == 0)
        return &handles[0];
    if (strcmp(charclass, "toupper") == 0)
        return &handles[1];
    errno = EINVAL;
    return 0;
}
