/* sigwait - POSIX.1-2024, <signal.h> */
#include "px_signal.h"
#include <signal.h>
#include <errno.h>
#include <stddef.h>
#include <unistd.h>
#include <sys/syscall.h>

int px_sigwait(const sigset_t *restrict set, int *restrict sig)
{
    int saved = errno, got;

    do
        got = px_sigwaitinfo(set, NULL);
    while (got < 0 && errno == EINTR);
    if (got < 0) {
        int err = errno;

        errno = saved;
        return err;
    }
    errno = saved;
    *sig = got;
    return 0;
}
