/* div - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"

div_t px_div(int num, int den)
{
    div_t r;

    r.quot = num / den;
    r.rem = num % den;
    return r;
}
