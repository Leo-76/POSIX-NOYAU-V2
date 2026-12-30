/* sched_get_priority_min - POSIX.1-2024, <sched.h> */
#include "px_sched.h"
#include <sched.h>
#include <sys/syscall.h>
#include <unistd.h>

int px_sched_get_priority_min(int policy)
{
    return (int)syscall(SYS_sched_get_priority_min, policy);
}
