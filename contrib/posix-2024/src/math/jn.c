/* jn - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

double px_jn(int n, double x)
{
    double r = (double)px_k_jn(n, x);

    return r;
}
