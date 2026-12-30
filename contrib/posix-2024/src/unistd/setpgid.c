/* setpgid - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <sys/syscall.h>
#include <unistd.h>

int px_setpgid(pid_t pid, pid_t group)
{
    return syscall(SYS_setpgid, pid, group);
}
