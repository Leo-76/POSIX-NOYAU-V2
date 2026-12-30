/* chown - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <fcntl.h>

int px_chown(const char *path, uid_t owner, gid_t group)
{
    return px_fchownat(AT_FDCWD, path, owner, group, 0);
}
