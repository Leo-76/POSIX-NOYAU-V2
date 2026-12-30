/* copysign - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

double px_copysign(double x, double y)
{
    return __builtin_copysign(x, y);
}
