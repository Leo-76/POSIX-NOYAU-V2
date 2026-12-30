/* cargf - POSIX.1-2024, <complex.h> */
#include "px_complex.h"
#include <complex.h>

float px_cargf(float _Complex z)
{
    return (float)px_cargl(z);
}
