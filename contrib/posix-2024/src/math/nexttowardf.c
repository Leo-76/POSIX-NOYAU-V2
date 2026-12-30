/* nexttowardf - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <math.h>

float px_nexttowardf(float x, long double y)
{
    if (isnan(x) || isnan(y))
        return (float)(x + y);
    if (x == y)
        return (float)y;
    return px_nextafterf(x, x < y ? (float)INFINITY : -(float)INFINITY);
}
