/* fmaxl - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

long double px_fmaxl(long double x, long double y)
{
    if (isnan(x))
        return y;
    if (isnan(y))
        return x;
    if (x == y)                     /* the zeros are ordered by sign */
        return signbit(y) ? x : y;
    return x > y ? x : y;
}
