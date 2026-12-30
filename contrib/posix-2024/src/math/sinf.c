/* sinf - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

float px_sinf(float x)
{
    float r = (float)px_k_sin(x);

    if (isnan(r) && !isnan(x))
        errno = EDOM;
    else if (isinf(r) && isfinite(x))
        errno = ERANGE;
    return r;
}
