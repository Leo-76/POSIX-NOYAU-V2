/* creal - POSIX.1-2024, <complex.h> */
#include "px_complex.h"
#include <complex.h>

double px_creal(double _Complex z)
{
    return (double)px_creall(z);
}
