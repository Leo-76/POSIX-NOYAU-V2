/* pthread_sigmask - POSIX.1-2024, <signal.h> */
#include "px_signal.h"
#include <signal.h>
#include <errno.h>
#include <stddef.h>
#include <unistd.h>
#include <sys/syscall.h>

/* Returns the error number and leaves errno unchanged. */
int px_pthread_sigmask(int how, const sigset_t *restrict set, sigset_t *restrict old)
{
    int saved = errno, err;

    err = syscall(SYS_rt_sigprocmask, how, set, old, 8) == 0 ? 0 : errno;
    errno = saved;
    return err;
}
