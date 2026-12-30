/* modfl - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

long double px_modfl(long double x, long double *ipart)
{
    long double whole, frac = px_k_modf(x, &whole);

    *ipart = (long double)whole;
    return (long double)frac;
}
