#include "k.h"
#include "buddy.h"
static void push(struct buddy *b, int p, int o) {
    b->order[p] = (signed char)o;
    b->isfree[p] = 1;
    b->prev[p] = -1;
    b->next[p] = b->head[o];
    if (b->head[o] >= 0) b->prev[b->head[o]] = p;
    b->head[o] = p;
}
static void unlink_blk(struct buddy *b, int p) {
    int o = b->order[p];
    if (b->prev[p] >= 0) b->next[b->prev[p]] = b->next[p]; else b->head[o] = b->next[p];
    if (b->next[p] >= 0) b->prev[b->next[p]] = b->prev[p];
    b->isfree[p] = 0;
}
void buddy_init(struct buddy *b) {
    memset(b, 0, sizeof *b);
    memset(b->order, -1, sizeof b->order);
    for (int i = 0; i <= BD_MAXORDER; i++) b->head[i] = -1;
}
void buddy_donne(struct buddy *b, int p) {
    b->order[p] = 0;
    buddy_free(b, p);
}
int buddy_alloc(struct buddy *b, int order) {
    if (order < 0 || order > BD_MAXORDER) return -1;
    int o = order;
    while (o <= BD_MAXORDER && b->head[o] < 0) o++;
    if (o > BD_MAXORDER) return -1;
    int p = b->head[o];
    unlink_blk(b, p);
    while (o > order) { o--; push(b, p + (1 << o), o); }
    b->order[p] = (signed char)order;
    return p;
}
int buddy_free(struct buddy *b, int p) {
    if (p < 0 || p >= BD_PAGES || b->order[p] < 0 || b->isfree[p]) return -1;
    int o = b->order[p];
    while (o < BD_MAXORDER) {
        int q = p ^ (1 << o);
        if (!b->isfree[q] || b->order[q] != o) break;
        unlink_blk(b, q);
        b->order[p > q ? p : q] = -1;
        p = p < q ? p : q;
        o++;
    }
    push(b, p, o);
    return 0;
}
