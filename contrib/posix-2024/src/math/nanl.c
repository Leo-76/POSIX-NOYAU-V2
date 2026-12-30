/* nanl - POSIX.1-2024, <math.h> */
#include "px_math.h"

long double px_nanl(const char *tag)
{
    (void)tag;
    return __builtin_nanl("");
}
