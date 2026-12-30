/* clock_settime - POSIX.1-2024, <time.h> */
#include "px_time.h"
#include <sys/syscall.h>
#include <unistd.h>

int px_clock_settime(clockid_t id, const struct timespec *ts)
{
    return (int)syscall(SYS_clock_settime, id, ts);
}
