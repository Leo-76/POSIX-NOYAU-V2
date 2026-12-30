/* lroundf - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include <limits.h>
#include "core.h"

long px_lroundf(float x)
{
    long double r = px_k_round(x);

    if (!(r >= -0x1p63L && r < 0x1p63L)) {
        errno = EDOM;
        return LONG_MIN;
    }
    return (long)r;
}
