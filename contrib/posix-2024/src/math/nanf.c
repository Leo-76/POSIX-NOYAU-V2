/* nanf - POSIX.1-2024, <math.h> */
#include "px_math.h"

float px_nanf(const char *tag)
{
    (void)tag;
    return __builtin_nanf("");
}
