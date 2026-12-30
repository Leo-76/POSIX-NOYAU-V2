/* sigtimedwait - POSIX.1-2024, <signal.h> */
#include "px_signal.h"
#include <signal.h>
#include <errno.h>
#include <stddef.h>
#include <unistd.h>
#include <sys/syscall.h>

int px_sigtimedwait(const sigset_t *restrict set, siginfo_t *restrict info,
                    const struct timespec *restrict timeout)
{
    return (int)syscall(SYS_rt_sigtimedwait, set, info, timeout, 8);
}
