/* y0 - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

double px_y0(double x)
{
    double r = (double)px_k_yn(0, x);

    if (x < 0)
        errno = EDOM;
    else if (x == 0 || isinf(r))
        errno = ERANGE;
    return r;
}
