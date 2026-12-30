/* setresgid - POSIX.1-2024, <unistd.h> */
#include "px_process.h"
#include <errno.h>
#include <sys/syscall.h>
#include <unistd.h>

/* Linux credentials are per thread: only the caller's change. */
int px_setresgid(gid_t r, gid_t e, gid_t s)
{
    return (int)syscall(SYS_setresgid, r, e, s);
}
