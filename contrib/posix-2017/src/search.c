/* <search.h>: hash table, binary tree (AVL), linear search, queues. */
#include <errno.h>
#include <search.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static ENTRY *table; static size_t tsize, tused;
int hcreate(size_t n) {
    if (table) return 0;
    size_t s = 8; while (s < n + n / 2 + 1) s *= 2;
    table = calloc(s, sizeof *table);
    if (!table) return 0;
    tsize = s; tused = 0;
    return 1;
}
void hdestroy(void) { free(table); table = NULL; tsize = tused = 0; }
ENTRY *hsearch(ENTRY item, ACTION action) {
    if (!table) { errno = ESRCH; return NULL; }
    size_t h = 2166136261u;
    for (const char *p = item.key; *p; p++) h = (h ^ (unsigned char)*p) * 16777619u;
    for (size_t i = 0; i < tsize; i++) {
        ENTRY *e = &table[(h + i) & (tsize - 1)];
        if (!e->key) {
            if (action == FIND) break;
            if (tused + 1 >= tsize) break;
            tused++; *e = item;
            return e;
        }
        if (!strcmp(e->key, item.key)) return e;
    }
    errno = action == FIND ? ESRCH : ENOMEM;
    return NULL;
}

typedef struct Node { const void *key; struct Node *kid[2]; int h; } Node;
static int height(Node *n) { return n ? n->h : 0; }
static void update(Node *n) { int a = height(n->kid[0]), b = height(n->kid[1]); n->h = 1 + (a > b ? a : b); }
static Node *rotate(Node *n, int d) {   /* lift kid[!d] */
    Node *c = n->kid[!d];
    n->kid[!d] = c->kid[d]; c->kid[d] = n;
    update(n); update(c);
    return c;
}
static void balance(Node **pn) {
    Node *n = *pn;
    int diff = height(n->kid[0]) - height(n->kid[1]);
    if (diff >= -1 && diff <= 1) { update(n); return; }
    int d = diff < 0;                   /* heavy side */
    Node *c = n->kid[d];
    if (height(c->kid[!d]) > height(c->kid[d])) n->kid[d] = rotate(c, d);
    *pn = rotate(n, !d);
}
static Node *insert(Node **pn, const void *key, int (*cmp)(const void *, const void *)) {
    Node *n = *pn;
    if (!n) {
        n = malloc(sizeof *n);
        if (n) *n = (Node){key, {0, 0}, 1}, *pn = n;
        return n;
    }
    int c = cmp(key, n->key);
    if (!c) return n;
    Node *r = insert(&n->kid[c > 0], key, cmp);
    balance(pn);
    return r;
}
void *tsearch(const void *key, void **root, int (*cmp)(const void *, const void *)) {
    return root ? insert((Node **)root, key, cmp) : NULL;
}
void *tfind(const void *key, void *const *root, int (*cmp)(const void *, const void *)) {
    if (!root) return NULL;
    for (Node *n = *root; n;) {
        int c = cmp(key, n->key);
        if (!c) return n;
        n = n->kid[c > 0];
    }
    return NULL;
}
static Node *popmin(Node **pn) {
    Node *n = *pn;
    if (!n->kid[0]) { *pn = n->kid[1]; return n; }
    Node *m = popmin(&n->kid[0]);
    balance(pn);
    return m;
}
/* returns 1 if removed; *parent receives the parent of the removed node */
static int removekey(Node **pn, const void *key, int (*cmp)(const void *, const void *), Node *up, Node **parent) {
    Node *n = *pn;
    if (!n) return 0;
    int c = cmp(key, n->key);
    if (c) {
        if (!removekey(&n->kid[c > 0], key, cmp, n, parent)) return 0;
    } else {
        *parent = up ? up : n;          /* unspecified non-null pointer when the root goes */
        if (!n->kid[0] || !n->kid[1]) { *pn = n->kid[!n->kid[0]]; free(n); return 1; }
        Node *m = popmin(&n->kid[1]);
        m->kid[0] = n->kid[0]; m->kid[1] = n->kid[1];
        *pn = m; free(n);
    }
    balance(pn);
    return 1;
}
void *tdelete(const void *restrict key, void **restrict root, int (*cmp)(const void *, const void *)) {
    Node *parent = NULL;
    return root && removekey((Node **)root, key, cmp, NULL, &parent) ? parent : NULL;
}
static void walk(const Node *n, void (*act)(const void *, VISIT, int), int level) {
    if (!n->kid[0] && !n->kid[1]) { act(n, leaf, level); return; }
    act(n, preorder, level);
    if (n->kid[0]) walk(n->kid[0], act, level + 1);
    act(n, postorder, level);
    if (n->kid[1]) walk(n->kid[1], act, level + 1);
    act(n, endorder, level);
}
void twalk(const void *root, void (*act)(const void *, VISIT, int)) { if (root && act) walk(root, act, 0); }

void *lfind(const void *key, const void *base, size_t *n, size_t w, int (*cmp)(const void *, const void *)) {
    const char *p = base;
    for (size_t i = 0; i < *n; i++, p += w) if (!cmp(key, p)) return (void *)p;
    return NULL;
}
void *lsearch(const void *key, void *base, size_t *n, size_t w, int (*cmp)(const void *, const void *)) {
    void *r = lfind(key, base, n, w, cmp);
    if (r) return r;
    r = (char *)base + (*n)++ * w;
    return memcpy(r, key, w);
}

struct q { struct q *next, *prev; };
void insque(void *elem, void *pred) {
    struct q *e = elem, *p = pred;
    if (!p) { e->next = e->prev = NULL; return; }
    e->next = p->next; e->prev = p; p->next = e;
    if (e->next) e->next->prev = e;
}
void remque(void *elem) {
    struct q *e = elem;
    if (e->next) e->next->prev = e->prev;
    if (e->prev) e->prev->next = e->next;
}
