/* clogl - POSIX.1-2024, <complex.h> */
#include "px_complex.h"
#include <complex.h>
#include <math.h>
#include "../math/core.h"

long double _Complex px_clogl(long double _Complex z)
{
    long double x = creall(z), y = cimagl(z);
    long double a = fabsl(x), b = fabsl(y), re;

    if (a < b) {
        long double t = a;

        a = b;
        b = t;
    }
    if (a > 0.5L && a < 1.5L && b < 1.5L)       /* |z| near 1: avoid cancellation */
        re = px_k_log1p((a - 1) * (a + 1) + b * b) / 2;
    else if (a > 0x1p8000L && isfinite(a))
        re = px_k_log(a) + px_k_log1p((b / a) * (b / a)) / 2;
    else
        re = px_k_log(px_k_hypot(x, y));
    return CMPLXL(re, px_k_atan2(y, x));
}
