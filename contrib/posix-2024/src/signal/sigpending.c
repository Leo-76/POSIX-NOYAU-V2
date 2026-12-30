/* sigpending - POSIX.1-2024, <signal.h> */
#include "px_signal.h"
#include <signal.h>
#include <errno.h>
#include <stddef.h>
#include <unistd.h>
#include <sys/syscall.h>
#include <string.h>

int px_sigpending(sigset_t *set)
{
    memset(set, 0, sizeof *set);
    return (int)syscall(SYS_rt_sigpending, set, 8);
}
