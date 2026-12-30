/* nan - POSIX.1-2024, <math.h> */
#include "px_math.h"

double px_nan(const char *tag)
{
    (void)tag;
    return __builtin_nan("");
}
