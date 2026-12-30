/* gmtime - POSIX.1-2024, <time.h> */
#include "px_time.h"

struct tm *px_gmtime(const time_t *timer)
{
    static struct tm out;

    return px_gmtime_r(timer, &out);
}
