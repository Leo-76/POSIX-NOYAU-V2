/* floorf - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

float px_floorf(float x)
{
    return (float)px_k_floor(x);
}
