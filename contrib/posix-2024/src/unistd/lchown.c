/* lchown - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <fcntl.h>

int px_lchown(const char *path, uid_t owner, gid_t group)
{
    return px_fchownat(AT_FDCWD, path, owner, group, AT_SYMLINK_NOFOLLOW);
}
