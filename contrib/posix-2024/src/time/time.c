/* time - POSIX.1-2024, <time.h> */
#include "px_time.h"
#include <stddef.h>

time_t px_time(time_t *out)
{
    struct timespec ts;

    if (px_clock_gettime(CLOCK_REALTIME, &ts) != 0)
        return (time_t)-1;
    if (out != NULL)
        *out = ts.tv_sec;
    return ts.tv_sec;
}
