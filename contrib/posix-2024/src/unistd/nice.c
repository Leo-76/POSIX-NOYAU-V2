/* nice - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <errno.h>
#include <sys/resource.h>

int px_nice(int incr)
{
    int old, value;

    errno = 0;
    old = getpriority(PRIO_PROCESS, 0);
    if (old == -1 && errno != 0)
        return -1;
    value = incr > 40 ? 19 : incr < -40 ? -20 : old + incr;
    value = value > 19 ? 19 : value < -20 ? -20 : value;
    if (setpriority(PRIO_PROCESS, 0, value) != 0) {
        if (errno == EACCES)
            errno = EPERM;
        return -1;
    }
    return value;
}
