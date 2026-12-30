/* sigsuspend - POSIX.1-2024, <signal.h> */
#include "px_signal.h"
#include <signal.h>
#include <errno.h>
#include <stddef.h>
#include <unistd.h>
#include <sys/syscall.h>

int px_sigsuspend(const sigset_t *mask)
{
    return (int)syscall(SYS_rt_sigsuspend, mask, 8);
}
