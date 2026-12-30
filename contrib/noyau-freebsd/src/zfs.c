#include <string.h>
#include "zfs.h"
/* Fletcher-style checksum, stored in the parent pointer rather than with the data. */
static uint64_t cksum(const uint8_t *d) {
    uint64_t a = 1, b = 0;
    for (int i = 0; i < Z_BSZ; i++) { a += d[i]; b += a; }
    return b << 32 | (a & 0xffffffff);
}
static int refd(const struct tree *t, int b) {
    for (int i = 0; i < Z_NOBJ; i++) if (t->obj[i].blk == b) return 1;
    return 0;
}
static int zalloc(const struct pool *p) {
    for (int b = 1; b < Z_NBLK; b++) {
        int used = refd(&p->live, b) || refd(&p->uber, b);
        for (int s = 0; s < Z_NSNAP && !used; s++) used = p->snapused[s] && refd(&p->snap[s], b);
        if (!used) return b;
    }
    return 0;
}
int z_write(struct pool *p, int o, const void *data) {
    if (o < 0 || o >= Z_NOBJ) return -1;
    int b = zalloc(p);
    if (!b) return -1;
    memcpy(p->disk[b], data, Z_BSZ);
    p->live.obj[o] = (struct bp){b, cksum(p->disk[b])};
    return 0;
}
int z_read(const struct pool *p, const struct tree *t, int o, void *data) {
    if (o < 0 || o >= Z_NOBJ || !t->obj[o].blk) return -1;
    const uint8_t *d = p->disk[t->obj[o].blk];
    if (cksum(d) != t->obj[o].sum) return -2;
    memcpy(data, d, Z_BSZ);
    return 0;
}
void z_commit(struct pool *p) { p->uber = p->live; }
void z_crash(struct pool *p) { p->live = p->uber; }
int z_snapshot(struct pool *p) {
    for (int s = 0; s < Z_NSNAP; s++)
        if (!p->snapused[s]) { p->snapused[s] = 1; p->snap[s] = p->uber; return s; }
    return -1;
}
