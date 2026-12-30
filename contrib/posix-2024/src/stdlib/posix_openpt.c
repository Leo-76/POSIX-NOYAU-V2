/* posix_openpt - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include <fcntl.h>

int px_posix_openpt(int flags)
{
    return open("/dev/ptmx", flags);
}
