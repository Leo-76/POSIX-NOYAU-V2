/* Server-side duplicate request cache and client leases (ch. 11). */
#include <stdint.h>
#define DRC_N 32
struct drc_ent { uint32_t client, xid; int used; long reply; };
struct drc { struct drc_ent e[DRC_N]; int next; };
/* Run op once per (client, xid); retransmissions get the cached reply. */
long drc_call(struct drc *d, uint32_t client, uint32_t xid, long (*op)(void *), void *arg);
struct lease { uint32_t client; uint64_t expires; };
int lease_take(struct lease *l, uint32_t client, uint64_t now, uint64_t term);
