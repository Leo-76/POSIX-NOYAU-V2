/* chdir - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <sys/syscall.h>
#include <unistd.h>

int px_chdir(const char *path)
{
    return syscall(SYS_chdir, path);
}
