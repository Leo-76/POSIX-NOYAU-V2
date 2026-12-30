/* csqrtl - POSIX.1-2024, <complex.h> */
#include "px_complex.h"
#include <complex.h>
#include <math.h>
#include "../math/core.h"

long double _Complex px_csqrtl(long double _Complex z)
{
    long double x = creall(z), y = cimagl(z);
    long double a, b, t;
    int scale = 0;

    if (isinf(y))
        return CMPLXL(INFINITY, y);
    if (isnan(x))
        return CMPLXL(x, isnan(y) ? y : (y - y) / (y - y));
    if (isinf(x)) {
        if (signbit(x))
            return CMPLXL(isnan(y) ? y : 0, copysignl(INFINITY, y));
        return CMPLXL(x, isnan(y) ? y : copysignl(0, y));
    }
    if (isnan(y))
        return CMPLXL(y, y);
    if (x == 0 && y == 0)
        return CMPLXL(0, y);
    a = fabsl(x);
    b = fabsl(y);
    if (a > 0x1p16000L || b > 0x1p16000L) {     /* avoid overflow */
        a /= 4;
        b /= 4;
        scale = 1;
    } else if (a < 0x1p-16000L && b < 0x1p-16000L) {
        a *= 0x1p128L;
        b *= 0x1p128L;
        scale = -64;
    }
    t = px_k_sqrt((a + px_k_hypot(a, b)) / 2);
    a = t;
    b = b / (2 * t);
    a = px_k_scalb(a, scale);
    b = px_k_scalb(b, scale);
    if (signbit(x))
        return CMPLXL(b, copysignl(a, y));
    return CMPLXL(a, copysignl(b, y));
}
