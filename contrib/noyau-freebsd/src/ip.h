/* Internet checksum, IPv4 reassembly, longest-prefix routing (ch. 13). */
#include <stddef.h>
#include <stdint.h>
uint16_t in_cksum(const void *p, size_t n);
#define RA_MAX 4096
struct reass { unsigned char data[RA_MAX], have[RA_MAX]; size_t total; };
/* 1 = datagram complete, 0 = need more, -1 = bad fragment */
int ip_reass(struct reass *r, size_t off, const void *p, size_t n, int more);
struct rnode { struct rnode *c[2]; int has; int ifindex; };
int rt_add(struct rnode *root, uint32_t dst, int plen, int ifindex);
int rt_lookup(const struct rnode *root, uint32_t dst);
void rt_free(struct rnode *root);   /* frees children, not root */
