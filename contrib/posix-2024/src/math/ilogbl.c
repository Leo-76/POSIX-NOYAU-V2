/* ilogbl - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include <limits.h>
#include "core.h"

int px_ilogbl(long double x)
{
    int e;

    if (x == 0 || isnan(x) || isinf(x)) {
        errno = EDOM;
        return x == 0 ? FP_ILOGB0 : isnan(x) ? FP_ILOGBNAN : INT_MAX;
    }
    px_k_frexp(x, &e);
    return e - 1;
}
