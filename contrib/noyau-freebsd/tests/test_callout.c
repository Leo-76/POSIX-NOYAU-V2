#include "t.h"
#include "callout.h"
static void inc(void *p) { ++*(int *)p; }
int main(void) {
    static struct wheel w; struct callout a = {0}, b = {0}, c = {0}; int na = 0, nb = 0, nc = 0;
    callout_reset(&w, &a, 3, inc, &na);
    callout_reset(&w, &b, 3 + CW_SIZE, inc, &nb);
    callout_reset(&w, &c, 3, inc, &nc);
    CHECK(callout_stop(&c) == 1 && callout_stop(&c) == 0);
    for (int i = 0; i < 3; i++) callout_tick(&w);
    CHECK(na == 1 && nb == 0 && nc == 0);
    for (int i = 0; i < CW_SIZE; i++) callout_tick(&w);
    CHECK(nb == 1 && na == 1);
    return 0;
}
