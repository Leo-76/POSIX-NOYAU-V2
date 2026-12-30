/* lgammal - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

long double px_lgammal(long double x)
{
    long double r = (long double)px_k_lgamma(x, px_signgam_location());

    if (isinf(r) && isfinite(x))
        errno = ERANGE;
    return r;
}
