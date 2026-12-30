/* cprojl - POSIX.1-2024, <complex.h> */
#include "px_complex.h"
#include <complex.h>
#include <math.h>
#include "../math/core.h"

long double _Complex px_cprojl(long double _Complex z)
{
    long double x = creall(z), y = cimagl(z);

    if (isinf(x) || isinf(y))
        return CMPLXL(INFINITY, copysignl(0, y));
    return z;
}
