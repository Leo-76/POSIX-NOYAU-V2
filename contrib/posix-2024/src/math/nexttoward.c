/* nexttoward - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <math.h>

double px_nexttoward(double x, long double y)
{
    if (isnan(x) || isnan(y))
        return (double)(x + y);
    if (x == y)
        return (double)y;
    return px_nextafter(x, x < y ? (double)INFINITY : -(double)INFINITY);
}
