/* sched_setscheduler - POSIX.1-2024, <sched.h> */
#include "px_sched.h"
#include <sched.h>
#include <sys/syscall.h>
#include <unistd.h>

int px_sched_setscheduler(pid_t pid, int policy, const struct sched_param *param)
{
    return (int)syscall(SYS_sched_setscheduler, pid, policy, param);
}
