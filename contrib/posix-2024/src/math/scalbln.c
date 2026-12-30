/* scalbln - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

double px_scalbln(double x, long n)
{
    double r = (double)px_k_scalb(x, n);

    if ((isinf(r) && isfinite(x)) || (r == 0 && x != 0))
        errno = ERANGE;
    return r;
}
