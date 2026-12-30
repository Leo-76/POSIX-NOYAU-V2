/* cimagf - POSIX.1-2024, <complex.h> */
#include "px_complex.h"
#include <complex.h>

float px_cimagf(float _Complex z)
{
    return (float)px_cimagl(z);
}
