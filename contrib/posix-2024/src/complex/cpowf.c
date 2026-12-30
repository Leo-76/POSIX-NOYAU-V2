/* cpowf - POSIX.1-2024, <complex.h> */
#include "px_complex.h"
#include <complex.h>

float _Complex px_cpowf(float _Complex x, float _Complex y)
{
    return (float _Complex)px_cpowl(x, y);
}
