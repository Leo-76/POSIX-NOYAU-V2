/* getsid - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <sys/syscall.h>
#include <unistd.h>

pid_t px_getsid(pid_t pid)
{
    return (pid_t)syscall(SYS_getsid, pid);
}
