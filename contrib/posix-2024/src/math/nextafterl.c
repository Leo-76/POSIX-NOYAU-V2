/* nextafterl - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

long double px_nextafterl(long double x, long double y)
{
    union px_ld u = {.f = x};

    if (isnan(x) || isnan(y))
        return x + y;
    if (x == y)
        return y;
    if (x == 0) {
        u.b.m = 1;
        u.b.se = signbit(y) ? 0x8000 : 0;
    } else if ((x < y) == (x > 0)) {
        /* the integer bit is explicit: carry into the exponent */
        if (++u.b.m == 0) {
            u.b.m = 1ULL << 63;
            u.b.se++;
        } else if ((u.b.se & 0x7fff) == 0 && u.b.m == 1ULL << 63) {
            u.b.se++;
        }
    } else {
        if ((u.b.se & 0x7fff) != 0 && u.b.m == 1ULL << 63) {
            u.b.se--;
            u.b.m = (u.b.se & 0x7fff) != 0 ? ~0ULL : ~0ULL >> 1;
        } else {
            u.b.m--;
        }
    }
    if (isinf(u.f) || !isnormal(u.f))
        errno = ERANGE;
    return u.f;
}
