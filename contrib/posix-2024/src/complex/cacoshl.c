/* cacoshl - POSIX.1-2024, <complex.h> */
#include "px_complex.h"
#include <complex.h>
#include <math.h>
#include "../math/core.h"

long double _Complex px_cacoshl(long double _Complex z)
{
    long double x = creall(z), y = cimagl(z);
    if (fabsl(x) > 0x1p40L || fabsl(y) > 0x1p40L || !isfinite(x) || !isfinite(y)) {
        /* far from the branch points: log(2z) is exact to working precision */
        long double _Complex l = px_clogl(z);
        long double m = creall(l) + PX_LN2, a = cimagl(l);
        return CMPLXL(m, a);
    }
    long double _Complex s1 = px_csqrtl(CMPLXL(x - 1, y)), s2 = px_csqrtl(CMPLXL(x + 1, y));

    return CMPLXL(px_k_asinh(creall(s1) * creall(s2) + cimagl(s1) * cimagl(s2)),
                  2 * px_k_atan2(cimagl(s1), creall(s2)));
}
