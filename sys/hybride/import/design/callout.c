#include <stddef.h>
#include "callout.h"
int callout_stop(struct callout *c) {
    if (!c->prevp) return 0;
    *c->prevp = c->next;
    if (c->next) c->next->prevp = c->prevp;
    c->prevp = NULL;
    return 1;
}
static void link_at(struct callout **head, struct callout *c) {
    c->next = *head;
    if (c->next) c->next->prevp = &c->next;
    c->prevp = head;
    *head = c;
}
void callout_reset(struct wheel *w, struct callout *c, uint64_t ticks, void (*fn)(void *), void *arg) {
    callout_stop(c);
    c->when = w->now + (ticks ? ticks : 1);
    c->fn = fn;
    c->arg = arg;
    link_at(&w->slot[c->when % CW_SIZE], c);
}
void callout_tick(struct wheel *w) {
    struct callout **s = &w->slot[++w->now % CW_SIZE], *c;
    /* Restart from the head after each call: a handler may stop or re-arm any callout. */
    for (c = *s; c;) {
        if (c->when != w->now) { c = c->next; continue; }
        callout_stop(c);
        c->fn(c->arg);
        c = *s;
    }
}
