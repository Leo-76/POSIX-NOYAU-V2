/* towupper - POSIX.1-2024, <wctype.h> */
#include "px_wctype.h"

wint_t px_towupper(wint_t wc)
{
    return px_iswlower(wc) ? wc - L'a' + L'A' : wc;
}
