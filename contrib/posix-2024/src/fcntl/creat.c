/* creat - POSIX.1-2024, <fcntl.h> */
#include "px_fcntl.h"
#include <fcntl.h>

int px_creat(const char *path, mode_t mode)
{
    return px_open(path, O_WRONLY | O_CREAT | O_TRUNC, mode);
}
