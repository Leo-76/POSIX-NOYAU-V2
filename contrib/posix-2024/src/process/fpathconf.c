/* fpathconf - POSIX.1-2024, <unistd.h> */
#include "px_process.h"
#include "pathconf.h"
#include <errno.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <sys/vfs.h>

long px_fpathconf(int fd, int name)
{
    struct statfs fs;

    return fstatfs(fd, &fs) != 0 ? -1 : px_pathconf_value(&fs, name);
}
