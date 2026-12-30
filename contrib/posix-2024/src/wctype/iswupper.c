/* iswupper - POSIX.1-2024, <wctype.h> */
#include "px_wctype.h"

int px_iswupper(wint_t wc)
{
    return wc >= L'A' && wc <= L'Z';
}
