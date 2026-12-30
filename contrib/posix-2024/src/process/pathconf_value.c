/* pathconf_value - POSIX.1-2024, <unistd.h> */
#include "px_process.h"
#include <errno.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <limits.h>
#include <sys/vfs.h>

/* Limits that depend on the file system, from its statfs data. */
long px_pathconf_value(const struct statfs *fs, int name)
{
    switch (name) {
    case _PC_NAME_MAX:          return fs->f_namelen;
    case _PC_PATH_MAX:          return PATH_MAX;
    case _PC_PIPE_BUF:          return PIPE_BUF;
    case _PC_LINK_MAX:          return fs->f_type == 0xef53 ? 65000 : 127;
    case _PC_MAX_CANON:
    case _PC_MAX_INPUT:         return 255;
    case _PC_CHOWN_RESTRICTED:
    case _PC_NO_TRUNC:
    case _PC_2_SYMLINKS:        return 1;
    case _PC_VDISABLE:          return 0;
    case _PC_FILESIZEBITS:      return 64;
    case _PC_SYMLINK_MAX:       return -1;
    default:
        errno = EINVAL;
        return -1;
    }
}
