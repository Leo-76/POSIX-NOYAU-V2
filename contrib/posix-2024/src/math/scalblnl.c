/* scalblnl - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

long double px_scalblnl(long double x, long n)
{
    long double r = (long double)px_k_scalb(x, n);

    if ((isinf(r) && isfinite(x)) || (r == 0 && x != 0))
        errno = ERANGE;
    return r;
}
