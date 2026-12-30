/* Priority run queues, interactivity score, priority propagation (ch. 4). Lower number = more urgent. */
#include <stdint.h>
#define NPRI 64
struct lock;
struct thread { int base, pri; struct thread *next; struct lock *blocked_on; struct lock *held; };
struct lock { struct thread *owner; struct thread *waiters; struct lock *next_held; };
struct runq { uint64_t bits; struct thread *head[NPRI], *tail[NPRI]; };
void runq_add(struct runq *q, struct thread *t);
struct thread *runq_choose(struct runq *q);
int interact_score(unsigned run, unsigned sleep);
/* 1 = acquired, 0 = blocked (priority lent to the owner chain). */
int lock_acquire(struct lock *l, struct thread *t);
struct thread *lock_release(struct lock *l);
