/* pselect - POSIX.1-2024, <sys/...> */
#include "px_system.h"
#include <errno.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <signal.h>
#include <sys/select.h>
#include <time.h>

int px_pselect(int n, fd_set *restrict r, fd_set *restrict w, fd_set *restrict e,
               const struct timespec *restrict timeout, const sigset_t *restrict mask)
{
    struct timespec left;
    struct {
        const sigset_t *set;
        size_t size;
    } arg = {mask, 8};

    if (timeout != NULL)
        left = *timeout;                    /* the kernel writes to it */
    return (int)syscall(SYS_pselect6, n, r, w, e, timeout != NULL ? &left : NULL, &arg);
}
