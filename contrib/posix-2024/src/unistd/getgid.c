/* getgid - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <sys/syscall.h>
#include <unistd.h>

gid_t px_getgid(void)
{
    return (gid_t)syscall(SYS_getgid);
}
