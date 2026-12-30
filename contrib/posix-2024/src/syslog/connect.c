/* Socket handling shared by <syslog.h>. */
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include "state.h"

void px_log_connect(void)
{
    struct sockaddr_un a = {.sun_family = AF_UNIX};

    if (px_logstate.fd >= 0)
        return;
    strncpy(a.sun_path, px_logstate.path, sizeof a.sun_path - 1);
    px_logstate.fd = socket(AF_UNIX, SOCK_DGRAM | SOCK_CLOEXEC, 0);
    if (px_logstate.fd >= 0 && connect(px_logstate.fd, (struct sockaddr *)&a, sizeof a) != 0) {
        close(px_logstate.fd);
        px_logstate.fd = -1;
    }
}

void px_closelog_keep_ident(void)
{
    if (px_logstate.fd >= 0)
        close(px_logstate.fd);
    px_logstate.fd = -1;
}
