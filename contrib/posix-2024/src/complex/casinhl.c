/* casinhl - POSIX.1-2024, <complex.h> */
#include "px_complex.h"
#include <complex.h>
#include <math.h>
#include "../math/core.h"

long double _Complex px_casinhl(long double _Complex z)
{
    long double _Complex w = px_casinl(CMPLXL(-cimagl(z), creall(z)));

    return CMPLXL(cimagl(w), -creall(w));
}
