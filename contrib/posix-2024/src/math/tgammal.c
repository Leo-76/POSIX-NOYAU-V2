/* tgammal - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

long double px_tgammal(long double x)
{
    long double r = (long double)px_k_tgamma(x);

    if (isnan(r) && !isnan(x))
        errno = EDOM;
    else if (isinf(r) && isfinite(x))
        errno = ERANGE;
    return r;
}
