/* statvfs - POSIX.1-2024, <sys/...> */
#include "px_system.h"
#include "convert.h"
#include <errno.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <sys/statvfs.h>
#include <sys/vfs.h>

int px_statvfs(const char *restrict path, struct statvfs *restrict out)
{
    struct statfs fs;

    if (statfs(path, &fs) != 0)
        return -1;
    px_statfs_convert(&fs, out);
    return 0;
}
