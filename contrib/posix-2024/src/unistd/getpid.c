/* getpid - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <sys/syscall.h>
#include <unistd.h>

pid_t px_getpid(void)
{
    return (pid_t)syscall(SYS_getpid);
}
