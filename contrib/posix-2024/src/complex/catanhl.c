/* catanhl - POSIX.1-2024, <complex.h> */
#include "px_complex.h"
#include <complex.h>
#include <math.h>
#include "../math/core.h"

long double _Complex px_catanhl(long double _Complex z)
{
    long double x = creall(z), y = cimagl(z);
    long double a = fabsl(x), re, im;

    if (a > 0x1p40L || fabsl(y) > 0x1p40L || isinf(x) || isinf(y)) {
        /* atanh(z) tends to 1/z + i pi/2 */
        long double h = px_k_hypot(x, y);

        re = isinf(h) ? 0 : (a / h) / h;
        return CMPLXL(copysignl(re, x), copysignl(PX_PI / 2, y));
    }
    re = px_k_log1p(4 * a / ((1 - a) * (1 - a) + y * y)) / 4;
    im = px_k_atan2(2 * y, (1 - a) * (1 + a) - y * y) / 2;
    return CMPLXL(copysignl(re, x), im);
}
