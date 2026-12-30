/* nearbyint - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include <fenv.h>
#include "core.h"

double px_nearbyint(double x)
{
    fenv_t env;
    double r;

    feholdexcept(&env);             /* no inexact exception */
    r = (double)px_k_rint(x);
    fesetenv(&env);
    return r;
}
