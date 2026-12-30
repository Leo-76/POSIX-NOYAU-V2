/* towctrans_l - POSIX.1-2024, <wctype.h> */
#include "px_wctype.h"

wint_t px_towctrans_l(wint_t wc, wctrans_t desc, locale_t loc)
{
    (void)loc;
    return px_towctrans(wc, desc);
}
