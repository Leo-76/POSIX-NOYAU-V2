/* ppoll - POSIX.1-2024, <poll.h> */
#include "px_poll.h"
#include <poll.h>
#include <signal.h>
#include <stddef.h>
#include <time.h>
#include <unistd.h>
#include <sys/syscall.h>

int px_ppoll(struct pollfd fds[], nfds_t n, const struct timespec *restrict timeout,
             const sigset_t *restrict mask)
{
    struct timespec left, *p = NULL;

    if (timeout != NULL) {      /* the kernel writes the remaining time back */
        left = *timeout;
        p = &left;
    }
    return (int)syscall(SYS_ppoll, fds, n, p, mask, 8);
}
