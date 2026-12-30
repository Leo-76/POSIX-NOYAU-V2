/* fmal - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

long double px_fmal(long double x, long double y, long double z)
{
    return (long double)px_k_fma(x, y, z, LDBL_MANT_DIG, LDBL_MIN_EXP, LDBL_MAX_EXP);
}
