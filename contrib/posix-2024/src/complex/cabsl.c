/* cabsl - POSIX.1-2024, <complex.h> */
#include "px_complex.h"
#include <complex.h>
#include <math.h>
#include "../math/core.h"

long double px_cabsl(long double _Complex z)
{
    return px_k_hypot(creall(z), cimagl(z));
}
