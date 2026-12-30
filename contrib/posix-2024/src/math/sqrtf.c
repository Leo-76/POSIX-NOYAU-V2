/* sqrtf - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

float px_sqrtf(float x)
{
    float r;

    __asm__ ("sqrtss %1, %0" : "=x"(r) : "x"(x));
    if (x < 0)
        errno = EDOM;
    return r;
}
