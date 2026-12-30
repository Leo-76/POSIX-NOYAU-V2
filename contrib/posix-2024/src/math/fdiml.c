/* fdiml - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

long double px_fdiml(long double x, long double y)
{
    long double r;

    if (isnan(x) || isnan(y))
        return x + y;
    r = x > y ? x - y : 0;
    if (isinf(r) && isfinite(x) && isfinite(y))
        errno = ERANGE;
    return r;
}
