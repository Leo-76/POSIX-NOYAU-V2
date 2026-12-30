/* sigwaitinfo - POSIX.1-2024, <signal.h> */
#include "px_signal.h"
#include <signal.h>
#include <errno.h>
#include <stddef.h>
#include <unistd.h>
#include <sys/syscall.h>

int px_sigwaitinfo(const sigset_t *restrict set, siginfo_t *restrict info)
{
    return px_sigtimedwait(set, info, NULL);
}
