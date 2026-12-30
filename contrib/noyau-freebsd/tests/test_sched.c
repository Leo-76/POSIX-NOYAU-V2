#include "t.h"
#include "sched.h"
int main(void) {
    static struct runq q;
    struct thread lo = {.base = 40, .pri = 40}, mid = {.base = 20, .pri = 20}, hi = {.base = 5, .pri = 5};
    runq_add(&q, &lo); runq_add(&q, &hi); runq_add(&q, &mid);
    CHECK(runq_choose(&q) == &hi && runq_choose(&q) == &mid && runq_choose(&q) == &lo && !runq_choose(&q));
    CHECK(interact_score(1, 100) < 50 && interact_score(100, 1) > 50);
    struct lock a = {0}, b = {0};
    CHECK(lock_acquire(&a, &lo) == 1);
    CHECK(lock_acquire(&b, &mid) == 1);
    CHECK(lock_acquire(&a, &mid) == 0 && lo.pri == 20);
    CHECK(lock_acquire(&b, &hi) == 0 && mid.pri == 5 && lo.pri == 5);
    CHECK(lock_release(&a) == &mid && lo.pri == 40 && mid.pri == 5);
    CHECK(lock_release(&b) == &hi && mid.pri == 20);
    return 0;
}
