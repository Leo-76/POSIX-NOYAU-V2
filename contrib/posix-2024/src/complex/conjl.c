/* conjl - POSIX.1-2024, <complex.h> */
#include "px_complex.h"
#include <complex.h>
#include <math.h>
#include "../math/core.h"

long double _Complex px_conjl(long double _Complex z)
{
    return CMPLXL(creall(z), -cimagl(z));
}
