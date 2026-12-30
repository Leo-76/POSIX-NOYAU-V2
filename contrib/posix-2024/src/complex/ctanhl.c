/* ctanhl - POSIX.1-2024, <complex.h> */
#include "px_complex.h"
#include <complex.h>
#include <math.h>
#include "../math/core.h"

long double _Complex px_ctanhl(long double _Complex z)
{
    long double x = creall(z), y = cimagl(z);
    long double t, beta, s, rho, den;

    if (isnan(x))
        return CMPLXL(x, y == 0 ? y : x);
    if (isinf(x))
        return CMPLXL(copysignl(1, x), copysignl(0, isfinite(y) ? px_k_sin(2 * y) : y));
    if (!isfinite(y))
        return CMPLXL(x == 0 ? x : y - y, y - y);
    if (fabsl(x) > 24)
        return CMPLXL(copysignl(1, x), 4 * px_k_sin(y) * px_k_cos(y) * px_k_exp(-2 * fabsl(x)));
    t = px_k_tan(y);
    beta = 1 + t * t;
    s = px_k_sinh(x);
    rho = px_k_sqrt(1 + s * s);
    den = 1 + beta * s * s;
    return CMPLXL(beta * rho * s / den, t / den);
}
