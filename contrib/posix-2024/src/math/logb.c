/* logb - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

double px_logb(double x)
{
    int e;

    if (x == 0) {
        errno = ERANGE;
        return -1 / __builtin_fabs(x);
    }
    if (isnan(x))
        return x;
    if (isinf(x))
        return __builtin_fabs(x);
    px_k_frexp(x, &e);
    return (double)(e - 1);
}
