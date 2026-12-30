#include "nfs.h"
long drc_call(struct drc *d, uint32_t c, uint32_t x, long (*op)(void *), void *arg) {
    for (int i = 0; i < DRC_N; i++)
        if (d->e[i].used && d->e[i].client == c && d->e[i].xid == x) return d->e[i].reply;
    long r = op(arg);
    d->e[d->next] = (struct drc_ent){c, x, 1, r};
    d->next = (d->next + 1) % DRC_N;
    return r;
}
int lease_take(struct lease *l, uint32_t c, uint64_t now, uint64_t term) {
    if (l->expires > now && l->client != c) return -1;
    l->client = c;
    l->expires = now + term;
    return 0;
}
