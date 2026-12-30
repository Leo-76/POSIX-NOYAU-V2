/* towctrans - POSIX.1-2024, <wctype.h> */
#include "px_wctype.h"

wint_t px_towctrans(wint_t wc, wctrans_t desc)
{
    if (desc == px_wctrans("tolower"))
        return px_towlower(wc);
    if (desc == px_wctrans("toupper"))
        return px_towupper(wc);
    return wc;
}
