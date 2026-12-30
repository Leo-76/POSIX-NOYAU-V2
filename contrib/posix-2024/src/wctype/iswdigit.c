/* iswdigit - POSIX.1-2024, <wctype.h> */
#include "px_wctype.h"

int px_iswdigit(wint_t wc)
{
    return wc >= L'0' && wc <= L'9';
}
