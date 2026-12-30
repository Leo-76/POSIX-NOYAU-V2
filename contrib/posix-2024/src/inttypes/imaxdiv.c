/* imaxdiv - POSIX.1-2024, <inttypes.h> */
#include "px_inttypes.h"

imaxdiv_t px_imaxdiv(intmax_t num, intmax_t den)
{
    imaxdiv_t r;

    r.quot = num / den;
    r.rem = num % den;
    return r;
}
