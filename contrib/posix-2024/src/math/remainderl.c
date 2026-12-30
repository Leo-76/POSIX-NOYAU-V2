/* remainderl - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

long double px_remainderl(long double x, long double y)
{
    int q;

    if (isinf(x) || y == 0)
        errno = EDOM;
    return (long double)px_k_remquo(x, y, &q);
}
