#include <string.h>
#include "vm.h"
int vm_attach(struct vm *v, struct space *s) {
    if (v->nsp == 8) return -1;
    memset(s, 0, sizeof *s);
    v->sp[v->nsp++] = s;
    return 0;
}
static int evict(struct vm *v, int victim) {
    int slot = 0;
    while (slot < 128 && v->swapref[slot]) slot++;
    if (slot == 128) return -1;
    memcpy(v->swap[slot], v->f[victim].data, VM_PSZ);
    for (int i = 0; i < v->nsp; i++)
        for (int p = 0; p < VM_PAGES; p++) {
            struct pte *e = &v->sp[i]->pt[p];
            if (e->present && e->frame == victim) {
                e->present = 0; e->swapped = 1; e->swap = slot;
                v->swapref[slot]++;
            }
        }
    v->f[victim].ref = 0;
    return 0;
}
/* Clock: a recently used frame gets one more turn. */
static int getframe(struct vm *v, int keep) {
    for (int i = 0; i < 3 * VM_FRAMES; i++) {
        int n = v->hand;
        v->hand = (v->hand + 1) % VM_FRAMES;
        if (n == keep) continue;
        if (!v->f[n].ref) return n;
        if (v->f[n].used) { v->f[n].used = 0; continue; }
        return evict(v, n) ? -1 : n;
    }
    return -1;
}
static int fault(struct vm *v, struct pte *e) {
    if (e->present) return 0;
    int n = getframe(v, -1);
    if (n < 0) return -1;
    v->faults++;
    if (e->swapped) {
        memcpy(v->f[n].data, v->swap[e->swap], VM_PSZ);
        v->swapref[e->swap]--;
        e->swapped = 0;
    } else {
        memset(v->f[n].data, 0, VM_PSZ);
    }
    v->f[n].ref = 1;
    e->frame = n; e->present = 1;
    return 0;
}
int vm_read(struct vm *v, struct space *s, size_t a) {
    if (a >= (size_t)VM_PAGES * VM_PSZ) return -1;
    struct pte *e = &s->pt[a / VM_PSZ];
    if (fault(v, e)) return -1;
    v->f[e->frame].used = 1;
    return v->f[e->frame].data[a % VM_PSZ];
}
int vm_write(struct vm *v, struct space *s, size_t a, unsigned char c) {
    if (vm_read(v, s, a) < 0) return -1;
    struct pte *e = &s->pt[a / VM_PSZ];
    if (v->f[e->frame].ref > 1) {              /* shared: copy first */
        int n = getframe(v, e->frame);
        if (n < 0) return -1;
        memcpy(v->f[n].data, v->f[e->frame].data, VM_PSZ);
        v->f[e->frame].ref--;
        v->f[n].ref = 1;
        e->frame = n;
    }
    v->f[e->frame].used = 1;
    v->f[e->frame].data[a % VM_PSZ] = c;
    return 0;
}
int vm_fork(struct vm *v, struct space *p, struct space *c) {
    if (vm_attach(v, c)) return -1;
    for (int i = 0; i < VM_PAGES; i++) {
        c->pt[i] = p->pt[i];
        if (p->pt[i].present) v->f[p->pt[i].frame].ref++;
        else if (p->pt[i].swapped) v->swapref[p->pt[i].swap]++;
    }
    return 0;
}
