/* trunc - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

double px_trunc(double x)
{
    return (double)px_k_trunc(x);
}
