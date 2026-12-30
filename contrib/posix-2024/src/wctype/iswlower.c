/* iswlower - POSIX.1-2024, <wctype.h> */
#include "px_wctype.h"

int px_iswlower(wint_t wc)
{
    return wc >= L'a' && wc <= L'z';
}
