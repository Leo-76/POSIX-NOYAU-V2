/* cpowl - POSIX.1-2024, <complex.h> */
#include "px_complex.h"
#include <complex.h>

long double _Complex px_cpowl(long double _Complex x, long double _Complex y)
{
    long double _Complex l;

    if (y == 0)
        return 1;
    if (x == 0 && creall(y) > 0)
        return 0;
    l = px_clogl(x);
    return px_cexpl(y * l);
}
