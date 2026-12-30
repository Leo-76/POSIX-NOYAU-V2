/* remquol - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

long double px_remquol(long double x, long double y, int *quo)
{
    return (long double)px_k_remquo(x, y, quo);
}
