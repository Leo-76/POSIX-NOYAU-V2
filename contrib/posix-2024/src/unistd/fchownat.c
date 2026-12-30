/* fchownat - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <sys/syscall.h>
#include <unistd.h>

int px_fchownat(int fd, const char *path, uid_t owner, gid_t group, int flag)
{
    return syscall(SYS_fchownat, fd, path, owner, group, flag);
}
