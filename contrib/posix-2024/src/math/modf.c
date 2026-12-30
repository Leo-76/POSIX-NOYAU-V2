/* modf - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

double px_modf(double x, double *ipart)
{
    long double whole, frac = px_k_modf(x, &whole);

    *ipart = (double)whole;
    return (double)frac;
}
