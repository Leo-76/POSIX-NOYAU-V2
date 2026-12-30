/* conjf - POSIX.1-2024, <complex.h> */
#include "px_complex.h"
#include <complex.h>

float _Complex px_conjf(float _Complex z)
{
    return (float _Complex)px_conjl(z);
}
