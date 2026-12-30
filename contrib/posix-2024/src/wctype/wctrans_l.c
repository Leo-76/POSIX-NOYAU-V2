/* wctrans_l - POSIX.1-2024, <wctype.h> */
#include "px_wctype.h"

wctrans_t px_wctrans_l(const char *charclass, locale_t loc)
{
    (void)loc;
    return px_wctrans(charclass);
}
