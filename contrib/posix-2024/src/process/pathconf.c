/* pathconf - POSIX.1-2024, <unistd.h> */
#include "px_process.h"
#include "pathconf.h"
#include <errno.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <sys/vfs.h>

long px_pathconf(const char *path, int name)
{
    struct statfs fs;

    return statfs(path, &fs) != 0 ? -1 : px_pathconf_value(&fs, name);
}
