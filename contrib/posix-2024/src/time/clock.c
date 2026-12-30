/* clock - POSIX.1-2024, <time.h> */
#include "px_time.h"

clock_t px_clock(void)
{
    struct timespec ts;

    if (px_clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &ts) != 0)
        return (clock_t)-1;
    return (clock_t)ts.tv_sec * CLOCKS_PER_SEC + ts.tv_nsec / (1000000000L / CLOCKS_PER_SEC);
}
