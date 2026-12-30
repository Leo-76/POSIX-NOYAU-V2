/* remainder - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

double px_remainder(double x, double y)
{
    int q;

    if (isinf(x) || y == 0)
        errno = EDOM;
    return (double)px_k_remquo(x, y, &q);
}
