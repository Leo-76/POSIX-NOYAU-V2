/* access - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <fcntl.h>

int px_access(const char *path, int mode)
{
    return px_faccessat(AT_FDCWD, path, mode, 0);
}
