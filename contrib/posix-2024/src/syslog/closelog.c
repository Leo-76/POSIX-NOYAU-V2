/* closelog - POSIX.1-2024, <syslog.h> */
#include "px_syslog.h"
#include <syslog.h>
#include <unistd.h>
#include "state.h"

void px_closelog(void)
{
    if (px_logstate.fd >= 0)
        close(px_logstate.fd);
    px_logstate.fd = -1;
    px_logstate.ident = NULL;
}
