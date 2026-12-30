/* iswspace - POSIX.1-2024, <wctype.h> */
#include "px_wctype.h"

int px_iswspace(wint_t wc)
{
    return wc == L' ' || (wc >= L'\t' && wc <= L'\r');
}
