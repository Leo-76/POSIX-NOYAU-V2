/* nexttowardl - POSIX.1-2024, <math.h> */
#include "px_math.h"

long double px_nexttowardl(long double x, long double y)
{
    return px_nextafterl(x, y);
}
