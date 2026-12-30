/* setlogmask - POSIX.1-2024, <syslog.h> */
#include "px_syslog.h"
#include <syslog.h>
#include "state.h"

int px_setlogmask(int mask)
{
    int old = px_logstate.mask;

    if (mask != 0)
        px_logstate.mask = mask;
    return old;
}
