/* getegid - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <sys/syscall.h>
#include <unistd.h>

gid_t px_getegid(void)
{
    return (gid_t)syscall(SYS_getegid);
}
