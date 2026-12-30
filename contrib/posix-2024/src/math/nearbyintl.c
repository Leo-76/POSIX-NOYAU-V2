/* nearbyintl - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include <fenv.h>
#include "core.h"

long double px_nearbyintl(long double x)
{
    fenv_t env;
    long double r;

    feholdexcept(&env);             /* no inexact exception */
    r = (long double)px_k_rint(x);
    fesetenv(&env);
    return r;
}
