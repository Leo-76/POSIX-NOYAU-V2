/* fabs - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

double px_fabs(double x)
{
    return __builtin_fabs(x);
}
