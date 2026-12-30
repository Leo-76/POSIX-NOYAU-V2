/* ccosl - POSIX.1-2024, <complex.h> */
#include "px_complex.h"
#include <complex.h>
#include <math.h>
#include "../math/core.h"

long double _Complex px_ccosl(long double _Complex z)
{
    return px_ccoshl(CMPLXL(-cimagl(z), creall(z)));
}
