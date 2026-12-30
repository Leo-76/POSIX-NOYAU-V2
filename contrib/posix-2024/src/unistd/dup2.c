/* dup2 - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <fcntl.h>
#include "../../include/px_fcntl.h"

int px_dup2(int fd, int to)
{
    if (fd == to)
        return px_fcntl(fd, F_GETFD) < 0 ? -1 : to;
    return px_dup3(fd, to, 0);
}
