/* copysignf - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

float px_copysignf(float x, float y)
{
    return __builtin_copysignf(x, y);
}
