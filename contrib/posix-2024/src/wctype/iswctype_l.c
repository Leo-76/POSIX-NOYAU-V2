/* iswctype_l - POSIX.1-2024, <wctype.h> */
#include "px_wctype.h"

int px_iswctype_l(wint_t wc, wctype_t charclass, locale_t loc)
{
    (void)loc;
    return px_iswctype(wc, charclass);
}
