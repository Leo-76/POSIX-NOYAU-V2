/* fdim - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

double px_fdim(double x, double y)
{
    double r;

    if (isnan(x) || isnan(y))
        return x + y;
    r = x > y ? x - y : 0;
    if (isinf(r) && isfinite(x) && isfinite(y))
        errno = ERANGE;
    return r;
}
