/* <net/if.h>; every function is prefixed with px_. */
#ifndef PX_NETIF_H
#define PX_NETIF_H

#include <net/if.h>

void px_if_freenameindex(struct if_nameindex *list);
char *px_if_indextoname(unsigned index, char *name);
struct if_nameindex *px_if_nameindex(void);
unsigned px_if_nametoindex(const char *name);

#endif
