/* remainderf - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

float px_remainderf(float x, float y)
{
    int q;

    if (isinf(x) || y == 0)
        errno = EDOM;
    return (float)px_k_remquo(x, y, &q);
}
