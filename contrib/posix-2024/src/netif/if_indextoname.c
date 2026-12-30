/* if_indextoname - POSIX.1-2024, <net/if.h> */
#include "px_netif.h"
#include <errno.h>
#include <net/if.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <unistd.h>

char *px_if_indextoname(unsigned index, char *name)
{
    struct ifreq req = {0};
    int fd, ok;

    fd = socket(AF_UNIX, SOCK_DGRAM | SOCK_CLOEXEC, 0);
    if (fd < 0)
        return NULL;
    req.ifr_ifindex = (int)index;
    ok = ioctl(fd, SIOCGIFNAME, &req) == 0;
    close(fd);
    if (!ok) {
        errno = ENXIO;
        return NULL;
    }
    memcpy(name, req.ifr_name, IF_NAMESIZE);
    return name;
}
