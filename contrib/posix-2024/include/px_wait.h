/* <sys/wait.h>; every function is prefixed with px_. */
#ifndef PX_WAIT_H
#define PX_WAIT_H

#include <sys/wait.h>
#include <sys/types.h>

pid_t px_wait(int *status);
int px_waitid(idtype_t type, id_t id, siginfo_t *info, int options);
pid_t px_waitpid(pid_t pid, int *status, int options);

#endif
