/* _Fork - POSIX.1-2024, <unistd.h> */
#include "px_process.h"
#include <errno.h>
#include <sys/syscall.h>
#include <unistd.h>

/* Raw fork: no handlers run and the C library is not informed, so a
 * multithreaded child may only use async-signal-safe functions. */
pid_t px__Fork(void)
{
    return (pid_t)syscall(SYS_fork);
}
