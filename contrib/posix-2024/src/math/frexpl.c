/* frexpl - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

long double px_frexpl(long double x, int *exp)
{
    return (long double)px_k_frexp(x, exp);
}
