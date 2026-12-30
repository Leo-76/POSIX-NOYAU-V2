/* ceil - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

double px_ceil(double x)
{
    return (double)px_k_ceil(x);
}
