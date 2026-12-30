/* if_freenameindex - POSIX.1-2024, <net/if.h> */
#include "px_netif.h"
#include <errno.h>
#include <net/if.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <unistd.h>
#include <stdlib.h>

void px_if_freenameindex(struct if_nameindex *list)
{
    if (list == NULL)
        return;
    for (struct if_nameindex *p = list; p->if_index != 0; p++)
        free(p->if_name);
    free(list);
}
