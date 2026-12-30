/* fma - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

double px_fma(double x, double y, double z)
{
    return (double)px_k_fma(x, y, z, DBL_MANT_DIG, DBL_MIN_EXP, DBL_MAX_EXP);
}
