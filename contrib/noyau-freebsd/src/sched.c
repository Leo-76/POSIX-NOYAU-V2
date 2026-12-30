#include <stddef.h>
#include "sched.h"
void runq_add(struct runq *q, struct thread *t) {
    int p = t->pri;
    t->next = NULL;
    if (q->head[p]) q->tail[p]->next = t; else q->head[p] = t;
    q->tail[p] = t;
    q->bits |= UINT64_C(1) << p;
}
struct thread *runq_choose(struct runq *q) {
    if (!q->bits) return NULL;
    int p = 0;
    while (!(q->bits >> p & 1)) p++;
    struct thread *t = q->head[p];
    q->head[p] = t->next;
    if (!q->head[p]) q->bits &= ~(UINT64_C(1) << p);
    return t;
}
/* 0..100: mostly-sleeping threads score below 50 (interactive), CPU hogs above. */
int interact_score(unsigned run, unsigned sleep) {
    if (run == sleep) return run ? 50 : 0;
    if (run > sleep) return 100 - (int)((uint64_t)sleep * 50 / run);
    return (int)((uint64_t)run * 50 / sleep);
}
static void recompute(struct thread *t) {
    int p = t->base;
    for (struct lock *l = t->held; l; l = l->next_held)
        for (struct thread *w = l->waiters; w; w = w->next)
            if (w->pri < p) p = w->pri;
    t->pri = p;
}
static void own(struct lock *l, struct thread *t) {
    l->owner = t;
    l->next_held = t->held;
    t->held = l;
}
int lock_acquire(struct lock *l, struct thread *t) {
    if (!l->owner) { own(l, t); return 1; }
    t->blocked_on = l;
    t->next = l->waiters;
    l->waiters = t;
    for (struct thread *o = l->owner; o && o->pri > t->pri; o = o->blocked_on ? o->blocked_on->owner : NULL)
        o->pri = t->pri;
    return 0;
}
struct thread *lock_release(struct lock *l) {
    struct thread *o = l->owner;
    for (struct lock **pp = &o->held; *pp; pp = &(*pp)->next_held)
        if (*pp == l) { *pp = l->next_held; break; }
    l->owner = NULL;
    recompute(o);
    struct thread **best = NULL;
    for (struct thread **pp = &l->waiters; *pp; pp = &(*pp)->next)
        if (!best || (*pp)->pri <= (*best)->pri) best = pp;
    if (!best) return NULL;
    struct thread *t = *best;
    *best = t->next;
    t->blocked_on = NULL;
    own(l, t);
    recompute(t);
    return t;
}
