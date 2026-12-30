/* link - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <fcntl.h>

int px_link(const char *p1, const char *p2)
{
    return px_linkat(AT_FDCWD, p1, AT_FDCWD, p2, 0);
}
