/* select - POSIX.1-2024, <sys/...> */
#include "px_system.h"
#include <errno.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <sys/select.h>

/* Linux updates *timeout to the time left; POSIX allows that. */
int px_select(int n, fd_set *restrict r, fd_set *restrict w, fd_set *restrict e, struct timeval *restrict timeout)
{
    return (int)syscall(SYS_select, n, r, w, e, timeout);
}
