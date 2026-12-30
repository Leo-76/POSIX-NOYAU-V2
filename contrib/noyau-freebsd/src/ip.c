#include <stdlib.h>
#include <string.h>
#include "ip.h"
uint16_t in_cksum(const void *p, size_t n) {
    const unsigned char *b = p;
    uint32_t s = 0;
    for (; n > 1; n -= 2, b += 2) {
        s += (uint32_t)(b[0] << 8 | b[1]);
        s = (s & 0xffff) + (s >> 16);
    }
    if (n) s += (uint32_t)b[0] << 8;
    while (s >> 16) s = (s & 0xffff) + (s >> 16);
    return (uint16_t)~s;
}
int ip_reass(struct reass *r, size_t off, const void *p, size_t n, int more) {
    if (off > RA_MAX || n > RA_MAX - off || (more && (n % 8 || !n)) || off % 8) return -1;
    if (r->total && (off + n > r->total || (!more && off + n != r->total))) return -1;
    if (!more) r->total = off + n;
    for (size_t i = 0; i < n; i++)      /* first copy wins on overlap */
        if (!r->have[off + i]) { r->data[off + i] = ((const unsigned char *)p)[i]; r->have[off + i] = 1; }
    if (!r->total) return 0;
    for (size_t i = 0; i < r->total; i++) if (!r->have[i]) return 0;
    return 1;
}
int rt_add(struct rnode *t, uint32_t dst, int plen, int ifi) {
    if (plen < 0 || plen > 32) return -1;
    for (int i = 0; i < plen; i++) {
        int bit = dst >> (31 - i) & 1;
        if (!t->c[bit] && !(t->c[bit] = calloc(1, sizeof *t))) return -1;
        t = t->c[bit];
    }
    t->has = 1;
    t->ifindex = ifi;
    return 0;
}
int rt_lookup(const struct rnode *t, uint32_t dst) {
    int best = -1;
    for (int i = 0; t; i++) {
        if (t->has) best = t->ifindex;
        if (i == 32) break;
        t = t->c[dst >> (31 - i) & 1];
    }
    return best;
}
void rt_free(struct rnode *t) {
    for (int i = 0; i < 2; i++)
        if (t->c[i]) { rt_free(t->c[i]); free(t->c[i]); t->c[i] = NULL; }
}
