/* rintf - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

float px_rintf(float x)
{
    return (float)px_k_rint(x);
}
