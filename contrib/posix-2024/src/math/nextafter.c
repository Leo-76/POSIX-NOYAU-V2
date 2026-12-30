/* nextafter - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include <stdint.h>
#include <string.h>

double px_nextafter(double x, double y)
{
    uint64_t u;

    if (isnan(x) || isnan(y))
        return x + y;
    if (x == y)
        return y;
    memcpy(&u, &x, sizeof u);
    if (x == 0) {                    /* smallest subnormal towards y */
        u = 1 | ((uint64_t)(signbit(y) != 0) << 63);
    } else if ((x < y) == (x > 0)) {
        u++;
    } else {
        u--;
    }
    memcpy(&x, &u, sizeof x);
    if (isinf(x) || !isnormal(x))
        errno = ERANGE;
    return x;
}
