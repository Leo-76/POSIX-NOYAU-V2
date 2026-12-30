/* carg - POSIX.1-2024, <complex.h> */
#include "px_complex.h"
#include <complex.h>

double px_carg(double _Complex z)
{
    return (double)px_cargl(z);
}
