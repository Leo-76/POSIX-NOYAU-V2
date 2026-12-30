/* logbl - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

long double px_logbl(long double x)
{
    int e;

    if (x == 0) {
        errno = ERANGE;
        return -1 / __builtin_fabsl(x);
    }
    if (isnan(x))
        return x;
    if (isinf(x))
        return __builtin_fabsl(x);
    px_k_frexp(x, &e);
    return (long double)(e - 1);
}
