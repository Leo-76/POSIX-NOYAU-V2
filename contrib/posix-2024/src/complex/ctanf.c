/* ctanf - POSIX.1-2024, <complex.h> */
#include "px_complex.h"
#include <complex.h>

float _Complex px_ctanf(float _Complex z)
{
    return (float _Complex)px_ctanl(z);
}
