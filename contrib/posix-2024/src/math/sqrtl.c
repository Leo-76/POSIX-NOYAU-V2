/* sqrtl - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

long double px_sqrtl(long double x)
{
    long double r = px_k_sqrt(x);
    if (x < 0)
        errno = EDOM;
    return r;
}
