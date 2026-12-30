/* sigaddset - POSIX.1-2024, <signal.h> */
#include "px_signal.h"
#include <signal.h>
#include <errno.h>
#include <stddef.h>
#include <unistd.h>
#include <sys/syscall.h>

/* The first word of sigset_t holds the 64 signals Linux knows. */
int px_sigaddset(sigset_t *set, int sig)
{
    if (sig < 1 || sig > 64) {
        errno = EINVAL;
        return -1;
    }
    *(unsigned long long *)set |= 1ULL << (sig - 1);
    return 0;
}
