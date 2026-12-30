/* sigismember - POSIX.1-2024, <signal.h> */
#include "px_signal.h"
#include <signal.h>
#include <errno.h>
#include <stddef.h>
#include <unistd.h>
#include <sys/syscall.h>

int px_sigismember(const sigset_t *set, int sig)
{
    if (sig < 1 || sig > 64) {
        errno = EINVAL;
        return -1;
    }
    return (int)((*(const unsigned long long *)set >> (sig - 1)) & 1);
}
