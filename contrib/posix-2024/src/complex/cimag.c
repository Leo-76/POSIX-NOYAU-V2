/* cimag - POSIX.1-2024, <complex.h> */
#include "px_complex.h"
#include <complex.h>

double px_cimag(double _Complex z)
{
    return (double)px_cimagl(z);
}
