/* timespec_get - POSIX.1-2024, <time.h> */
#include "px_time.h"

int px_timespec_get(struct timespec *ts, int base)
{
    return base == TIME_UTC && px_clock_gettime(CLOCK_REALTIME, ts) == 0 ? base : 0;
}
