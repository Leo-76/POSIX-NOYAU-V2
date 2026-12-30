/* iswalnum - POSIX.1-2024, <wctype.h> */
#include "px_wctype.h"

int px_iswalnum(wint_t wc)
{
    return px_iswalpha(wc) || px_iswdigit(wc);
}
