/* cacosh - POSIX.1-2024, <complex.h> */
#include "px_complex.h"
#include <complex.h>

double _Complex px_cacosh(double _Complex z)
{
    return (double _Complex)px_cacoshl(z);
}
