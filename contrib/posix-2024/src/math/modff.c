/* modff - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

float px_modff(float x, float *ipart)
{
    long double whole, frac = px_k_modf(x, &whole);

    *ipart = (float)whole;
    return (float)frac;
}
