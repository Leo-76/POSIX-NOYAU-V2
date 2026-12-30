/* <sched.h>; every function is prefixed with px_. */
#ifndef PX_SCHED_H
#define PX_SCHED_H

#include <sched.h>

int px_sched_get_priority_max(int policy);
int px_sched_get_priority_min(int policy);
int px_sched_getparam(pid_t pid, struct sched_param *param);
int px_sched_getscheduler(pid_t pid);
int px_sched_rr_get_interval(pid_t pid, struct timespec *interval);
int px_sched_setparam(pid_t pid, const struct sched_param *param);
int px_sched_setscheduler(pid_t pid, int policy, const struct sched_param *param);
int px_sched_yield(void);

#endif
