/* clock_gettime - POSIX.1-2024, <time.h> */
#include "px_time.h"
#include <sys/syscall.h>
#include <unistd.h>

int px_clock_gettime(clockid_t id, struct timespec *ts)
{
    return (int)syscall(SYS_clock_gettime, id, ts);
}
