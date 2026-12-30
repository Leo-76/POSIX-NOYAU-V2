/* fminf - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

float px_fminf(float x, float y)
{
    if (isnan(x))
        return y;
    if (isnan(y))
        return x;
    if (x == y)                     /* the zeros are ordered by sign */
        return signbit(x) ? x : y;
    return x < y ? x : y;
}
