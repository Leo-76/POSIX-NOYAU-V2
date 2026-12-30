/* sched_getparam - POSIX.1-2024, <sched.h> */
#include "px_sched.h"
#include <sched.h>
#include <sys/syscall.h>
#include <unistd.h>

int px_sched_getparam(pid_t pid, struct sched_param *param)
{
    return (int)syscall(SYS_sched_getparam, pid, param);
}
