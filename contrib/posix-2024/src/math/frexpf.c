/* frexpf - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

float px_frexpf(float x, int *exp)
{
    return (float)px_k_frexp(x, exp);
}
