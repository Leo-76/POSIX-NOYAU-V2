/* ccoshl - POSIX.1-2024, <complex.h> */
#include "px_complex.h"
#include <complex.h>
#include <math.h>
#include "../math/core.h"

long double _Complex px_ccoshl(long double _Complex z)
{
    long double x = creall(z), y = cimagl(z);

    if (y == 0)
        return CMPLXL(px_k_cosh(x), isnan(x) ? y : copysignl(0, x) * y);
    if (x == 0 && !isfinite(y))
        return CMPLXL(y - y, 0);
    return CMPLXL(px_k_cosh(x) * px_k_cos(y), px_k_sinh(x) * px_k_sin(y));
}
