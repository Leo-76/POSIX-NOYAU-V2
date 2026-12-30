/* llrintl - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include <limits.h>
#include "core.h"

long long px_llrintl(long double x)
{
    long double r = px_k_rint(x);

    if (!(r >= -0x1p63L && r < 0x1p63L)) {
        errno = EDOM;
        return LLONG_MIN;
    }
    return (long long)r;
}
