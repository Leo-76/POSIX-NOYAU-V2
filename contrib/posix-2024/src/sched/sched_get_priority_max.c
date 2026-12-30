/* sched_get_priority_max - POSIX.1-2024, <sched.h> */
#include "px_sched.h"
#include <sched.h>
#include <sys/syscall.h>
#include <unistd.h>

int px_sched_get_priority_max(int policy)
{
    return (int)syscall(SYS_sched_get_priority_max, policy);
}
