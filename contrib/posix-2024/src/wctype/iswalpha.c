/* iswalpha - POSIX.1-2024, <wctype.h> */
#include "px_wctype.h"

int px_iswalpha(wint_t wc)
{
    return px_iswupper(wc) || px_iswlower(wc);
}
