/* iswgraph - POSIX.1-2024, <wctype.h> */
#include "px_wctype.h"

int px_iswgraph(wint_t wc)
{
    return wc > 32 && wc < 127;
}
