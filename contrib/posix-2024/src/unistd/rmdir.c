/* rmdir - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <fcntl.h>

int px_rmdir(const char *path)
{
    return px_unlinkat(AT_FDCWD, path, AT_REMOVEDIR);
}
