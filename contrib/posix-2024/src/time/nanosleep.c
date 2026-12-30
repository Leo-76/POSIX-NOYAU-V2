/* nanosleep - POSIX.1-2024, <time.h> */
#include "px_time.h"
#include <sys/syscall.h>
#include <unistd.h>

int px_nanosleep(const struct timespec *req, struct timespec *rem)
{
    return (int)syscall(SYS_nanosleep, req, rem);
}
