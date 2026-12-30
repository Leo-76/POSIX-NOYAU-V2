/* pipe - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <fcntl.h>

int px_pipe(int fd[2])
{
    return px_pipe2(fd, 0);
}
