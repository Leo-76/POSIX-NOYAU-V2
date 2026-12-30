/* logbf - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

float px_logbf(float x)
{
    int e;

    if (x == 0) {
        errno = ERANGE;
        return -1 / __builtin_fabsf(x);
    }
    if (isnan(x))
        return x;
    if (isinf(x))
        return __builtin_fabsf(x);
    px_k_frexp(x, &e);
    return (float)(e - 1);
}
