/* cargl - POSIX.1-2024, <complex.h> */
#include "px_complex.h"
#include <complex.h>
#include <math.h>
#include "../math/core.h"

long double px_cargl(long double _Complex z)
{
    return px_k_atan2(cimagl(z), creall(z));
}
