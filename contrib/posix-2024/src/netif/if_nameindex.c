/* if_nameindex - POSIX.1-2024, <net/if.h> */
#include "px_netif.h"
#include <errno.h>
#include <net/if.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>

/* The interfaces of this network namespace, from /proc/net/dev. */
struct if_nameindex *px_if_nameindex(void)
{
    FILE *f = fopen("/proc/net/dev", "re");
    struct if_nameindex *list = calloc(1, sizeof *list), *grown;
    char line[512];
    size_t n = 0;

    while (f != NULL && list != NULL && fgets(line, sizeof line, f) != NULL) {
        char *colon = strchr(line, ':'), *name = line;
        unsigned index;

        if (colon == NULL)
            continue;                       /* the two header lines */
        *colon = '\0';
        name += strspn(name, " ");
        index = px_if_nametoindex(name);
        if (index == 0)
            continue;
        grown = realloc(list, (n + 2) * sizeof *list);
        if (grown == NULL)
            goto fail;
        list = grown;
        list[n + 1] = (struct if_nameindex){0, NULL};
        list[n].if_index = index;
        list[n].if_name = strdup(name);
        if (list[n].if_name == NULL) {
            list[n].if_index = 0;
            goto fail;
        }
        n++;
    }
    if (f == NULL)
        goto fail;
    fclose(f);
    return list;
fail:
    if (f != NULL)
        fclose(f);
    px_if_freenameindex(list);
    errno = ENOBUFS;
    return NULL;
}
