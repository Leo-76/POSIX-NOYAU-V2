/* sched_setparam - POSIX.1-2024, <sched.h> */
#include "px_sched.h"
#include <sched.h>
#include <sys/syscall.h>
#include <unistd.h>

int px_sched_setparam(pid_t pid, const struct sched_param *param)
{
    return (int)syscall(SYS_sched_setparam, pid, param);
}
