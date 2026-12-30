/* copysignl - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

long double px_copysignl(long double x, long double y)
{
    return __builtin_copysignl(x, y);
}
