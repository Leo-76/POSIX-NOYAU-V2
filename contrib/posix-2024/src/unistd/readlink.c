/* readlink - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <fcntl.h>

ssize_t px_readlink(const char *restrict path, char *restrict buf, size_t n)
{
    return px_readlinkat(AT_FDCWD, path, buf, n);
}
