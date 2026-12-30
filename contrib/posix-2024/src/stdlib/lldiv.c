/* lldiv - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"

lldiv_t px_lldiv(long long num, long long den)
{
    lldiv_t r;

    r.quot = num / den;
    r.rem = num % den;
    return r;
}
