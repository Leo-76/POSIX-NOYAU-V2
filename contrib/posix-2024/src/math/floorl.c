/* floorl - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

long double px_floorl(long double x)
{
    return (long double)px_k_floor(x);
}
