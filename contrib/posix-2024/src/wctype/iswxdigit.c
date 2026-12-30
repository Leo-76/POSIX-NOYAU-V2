/* iswxdigit - POSIX.1-2024, <wctype.h> */
#include "px_wctype.h"

int px_iswxdigit(wint_t wc)
{
    return px_iswdigit(wc) || (wc >= L'a' && wc <= L'f') || (wc >= L'A' && wc <= L'F');
}
