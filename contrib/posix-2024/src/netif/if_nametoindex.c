/* if_nametoindex - POSIX.1-2024, <net/if.h> */
#include "px_netif.h"
#include <errno.h>
#include <net/if.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <unistd.h>

unsigned px_if_nametoindex(const char *name)
{
    struct ifreq req = {0};
    int fd, ok;

    if (strlen(name) >= sizeof req.ifr_name) {
        errno = ENODEV;
        return 0;
    }
    strcpy(req.ifr_name, name);
    fd = socket(AF_UNIX, SOCK_DGRAM | SOCK_CLOEXEC, 0);
    if (fd < 0)
        return 0;
    ok = ioctl(fd, SIOCGIFINDEX, &req) == 0;
    close(fd);
    return ok ? (unsigned)req.ifr_ifindex : 0;
}
