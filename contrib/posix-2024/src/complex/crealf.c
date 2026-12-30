/* crealf - POSIX.1-2024, <complex.h> */
#include "px_complex.h"
#include <complex.h>

float px_crealf(float _Complex z)
{
    return (float)px_creall(z);
}
