/* geteuid - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <sys/syscall.h>
#include <unistd.h>

uid_t px_geteuid(void)
{
    return (uid_t)syscall(SYS_geteuid);
}
