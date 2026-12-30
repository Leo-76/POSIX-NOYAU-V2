/* openlog - POSIX.1-2024, <syslog.h> */
#include "px_syslog.h"
#include <syslog.h>
#include "state.h"

struct px_logstate px_logstate = {.facility = LOG_USER, .mask = 0xff, .fd = -1, .path = "/dev/log"};

void px_openlog(const char *ident, int option, int facility)
{
    px_logstate.ident = ident;
    px_logstate.option = option;
    if (facility != 0 && (facility & ~LOG_FACMASK) == 0)
        px_logstate.facility = facility;
    if (option & LOG_NDELAY)
        px_log_connect();
}
