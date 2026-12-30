/* symlink - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <fcntl.h>

int px_symlink(const char *target, const char *path)
{
    return px_symlinkat(target, AT_FDCWD, path);
}
