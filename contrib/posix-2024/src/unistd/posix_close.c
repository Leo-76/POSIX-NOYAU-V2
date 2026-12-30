/* posix_close - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"

int px_posix_close(int fd, int flag)
{
    (void)flag;    /* Linux always releases the descriptor */
    return px_close(fd);
}
