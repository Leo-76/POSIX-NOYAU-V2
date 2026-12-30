/* iswdigit_l - POSIX.1-2024, <wctype.h> */
#include "px_wctype.h"

/* C/POSIX locale only. */
int px_iswdigit_l(wint_t wc, locale_t loc)
{
    (void)loc;
    return px_iswdigit(wc);
}
