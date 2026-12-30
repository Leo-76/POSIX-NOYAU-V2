/* setegid - POSIX.1-2024, <unistd.h> */
#include "px_process.h"
#include <errno.h>
#include <sys/syscall.h>
#include <unistd.h>

/* Linux credentials are per thread: only the caller's change. */
int px_setegid(gid_t id)
{
    return (int)syscall(SYS_setresgid, -1, id, -1);
}
