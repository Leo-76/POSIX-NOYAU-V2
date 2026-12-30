/* getgroups - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <sys/syscall.h>
#include <unistd.h>

int px_getgroups(int n, gid_t list[])
{
    return syscall(SYS_getgroups, n, list);
}
