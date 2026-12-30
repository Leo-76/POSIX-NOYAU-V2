/* floor - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

double px_floor(double x)
{
    return (double)px_k_floor(x);
}
