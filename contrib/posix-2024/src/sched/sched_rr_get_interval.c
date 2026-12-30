/* sched_rr_get_interval - POSIX.1-2024, <sched.h> */
#include "px_sched.h"
#include <sched.h>
#include <sys/syscall.h>
#include <unistd.h>

int px_sched_rr_get_interval(pid_t pid, struct timespec *interval)
{
    return (int)syscall(SYS_sched_rr_get_interval, pid, interval);
}
