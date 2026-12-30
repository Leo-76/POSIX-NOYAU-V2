/* atan2f - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

float px_atan2f(float y, float x)
{
    float r = (float)px_k_atan2(y, x);

    if (isnan(r) && !isnan(x) && !isnan(y))
        errno = EDOM;
    else if (isinf(r) && isfinite(x) && isfinite(y))
        errno = ERANGE;
    return r;
}
