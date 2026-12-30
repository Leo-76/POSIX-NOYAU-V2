/* y1 - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

double px_y1(double x)
{
    double r = (double)px_k_yn(1, x);

    if (x < 0)
        errno = EDOM;
    else if (x == 0 || isinf(r))
        errno = ERANGE;
    return r;
}
