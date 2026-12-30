/* towlower - POSIX.1-2024, <wctype.h> */
#include "px_wctype.h"

wint_t px_towlower(wint_t wc)
{
    return px_iswupper(wc) ? wc - L'A' + L'a' : wc;
}
