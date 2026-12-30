/* iswctype - POSIX.1-2024, <wctype.h> */
#include "px_wctype.h"

int px_iswctype(wint_t wc, wctype_t charclass)
{
    static int (*const tests[])(wint_t) = {px_iswalnum, px_iswalpha, px_iswblank, px_iswcntrl, px_iswdigit, px_iswgraph, px_iswlower, px_iswprint, px_iswpunct, px_iswspace, px_iswupper, px_iswxdigit};

    if (charclass < 1 || charclass > sizeof tests / sizeof *tests)
        return 0;
    return tests[charclass - 1](wc);
}
