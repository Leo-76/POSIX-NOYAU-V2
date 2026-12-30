/* sqrt - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

double px_sqrt(double x)
{
    double r;

    __asm__ ("sqrtsd %1, %0" : "=x"(r) : "x"(x));
    if (x < 0)
        errno = EDOM;
    return r;
}
