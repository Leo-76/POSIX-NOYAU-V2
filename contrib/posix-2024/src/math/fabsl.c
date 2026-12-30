/* fabsl - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

long double px_fabsl(long double x)
{
    return __builtin_fabsl(x);
}
