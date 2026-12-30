/* casinl - POSIX.1-2024, <complex.h> */
#include "px_complex.h"
#include <complex.h>
#include <math.h>
#include "../math/core.h"

long double _Complex px_casinl(long double _Complex z)
{
    long double x = creall(z), y = cimagl(z);
    if (fabsl(x) > 0x1p40L || fabsl(y) > 0x1p40L || !isfinite(x) || !isfinite(y)) {
        /* far from the branch points: log(2z) is exact to working precision */
        long double _Complex l = px_clogl(z);
        long double m = creall(l) + PX_LN2, a = cimagl(l);
        a = px_k_atan2(fabsl(x), fabsl(y));
        return CMPLXL(copysignl(a, x), copysignl(m, y));
    }
    long double _Complex s1 = px_csqrtl(CMPLXL(1 - x, -y)), s2 = px_csqrtl(CMPLXL(1 + x, y));

    return CMPLXL(px_k_atan2(x, creall(s1) * creall(s2) - cimagl(s1) * cimagl(s2)),
                  px_k_asinh(creall(s1) * cimagl(s2) - cimagl(s1) * creall(s2)));
}
