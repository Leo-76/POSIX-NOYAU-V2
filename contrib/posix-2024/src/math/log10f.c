/* log10f - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

float px_log10f(float x)
{
    float r = (float)px_k_log10(x);

    if (isnan(r) && !isnan(x))
        errno = EDOM;
    else if (isinf(r) && isfinite(x))
        errno = ERANGE;
    return r;
}
