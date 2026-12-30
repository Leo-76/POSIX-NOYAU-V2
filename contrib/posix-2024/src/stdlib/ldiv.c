/* ldiv - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"

ldiv_t px_ldiv(long num, long den)
{
    ldiv_t r;

    r.quot = num / den;
    r.rem = num % den;
    return r;
}
