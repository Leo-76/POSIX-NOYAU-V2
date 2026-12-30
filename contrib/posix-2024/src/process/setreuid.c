/* setreuid - POSIX.1-2024, <unistd.h> */
#include "px_process.h"
#include <errno.h>
#include <sys/syscall.h>
#include <unistd.h>

/* Linux credentials are per thread: only the caller's change. */
int px_setreuid(uid_t r, uid_t e)
{
    return (int)syscall(SYS_setreuid, r, e);
}
