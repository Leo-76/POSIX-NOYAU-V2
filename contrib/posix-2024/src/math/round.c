/* round - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

double px_round(double x)
{
    return (double)px_k_round(x);
}
