/* chmod - POSIX.1-2024, <sys/stat.h> */
#include "px_stat.h"
#include <fcntl.h>
#include <sys/stat.h>

int px_chmod(const char *path, mode_t mode)
{
    return px_fchmodat(AT_FDCWD, path, mode, 0);
}
