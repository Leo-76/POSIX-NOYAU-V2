/* cexpl - POSIX.1-2024, <complex.h> */
#include "px_complex.h"
#include <complex.h>
#include <math.h>
#include "../math/core.h"

long double _Complex px_cexpl(long double _Complex z)
{
    long double x = creall(z), y = cimagl(z);
    long double e;

    if (y == 0)
        return CMPLXL(px_k_exp(x), y);
    if (isinf(x) && !isfinite(y)) {
        if (signbit(x))
            return CMPLXL(0, 0);
        return CMPLXL(x, y - y);
    }
    if (!isfinite(y))
        return CMPLXL(y - y, y - y);
    if (x > 11000) {                            /* split the exponential */
        e = px_k_exp(x / 2);
        return CMPLXL(e * px_k_cos(y) * e, e * px_k_sin(y) * e);
    }
    e = px_k_exp(x);
    return CMPLXL(e * px_k_cos(y), e * px_k_sin(y));
}
