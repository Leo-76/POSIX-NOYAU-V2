/* j1 - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

double px_j1(double x)
{
    double r = (double)px_k_jn(1, x);

    return r;
}
