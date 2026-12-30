/* ceilf - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

float px_ceilf(float x)
{
    return (float)px_k_ceil(x);
}
