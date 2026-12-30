/* hypot - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

double px_hypot(double x, double y)
{
    double r = (double)px_k_hypot(x, y);

    if (isnan(r) && !isnan(x) && !isnan(y))
        errno = EDOM;
    else if (isinf(r) && isfinite(x) && isfinite(y))
        errno = ERANGE;
    return r;
}
