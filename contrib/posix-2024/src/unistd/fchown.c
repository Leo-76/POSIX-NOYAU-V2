/* fchown - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <sys/syscall.h>
#include <unistd.h>

int px_fchown(int fd, uid_t owner, gid_t group)
{
    return syscall(SYS_fchown, fd, owner, group);
}
