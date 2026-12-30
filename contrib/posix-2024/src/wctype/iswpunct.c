/* iswpunct - POSIX.1-2024, <wctype.h> */
#include "px_wctype.h"

int px_iswpunct(wint_t wc)
{
    return px_iswgraph(wc) && !px_iswalnum(wc);
}
