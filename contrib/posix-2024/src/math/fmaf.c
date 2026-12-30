/* fmaf - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

float px_fmaf(float x, float y, float z)
{
    return (float)px_k_fma(x, y, z, FLT_MANT_DIG, FLT_MIN_EXP, FLT_MAX_EXP);
}
