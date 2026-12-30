/* sched_yield - POSIX.1-2024, <sched.h> */
#include "px_sched.h"
#include <sched.h>
#include <sys/syscall.h>
#include <unistd.h>

int px_sched_yield(void)
{
    return (int)syscall(SYS_sched_yield);
}
