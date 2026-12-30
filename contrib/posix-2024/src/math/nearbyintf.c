/* nearbyintf - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include <fenv.h>
#include "core.h"

float px_nearbyintf(float x)
{
    fenv_t env;
    float r;

    feholdexcept(&env);             /* no inexact exception */
    r = (float)px_k_rint(x);
    fesetenv(&env);
    return r;
}
