#define _GNU_SOURCE
#include <errno.h>
#include <pthread.h>
#include <sched.h>
#include <stdint.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include "p17.h"
P(pthread_mutex_init) P(pthread_mutex_lock) P(pthread_mutex_unlock) P(pthread_mutex_trylock) P(pthread_mutex_timedlock) P(pthread_mutex_destroy) P(pthread_mutex_consistent)
P(pthread_mutexattr_init) P(pthread_mutexattr_settype) P(pthread_mutexattr_setpshared) P(pthread_mutexattr_setrobust) P(pthread_mutexattr_setprotocol) P(pthread_mutexattr_gettype)
P(pthread_cond_init) P(pthread_cond_wait) P(pthread_cond_timedwait) P(pthread_cond_signal) P(pthread_cond_broadcast) P(pthread_condattr_init) P(pthread_condattr_setclock)
P(pthread_rwlock_init) P(pthread_rwlock_rdlock) P(pthread_rwlock_wrlock) P(pthread_rwlock_unlock) P(pthread_rwlock_tryrdlock) P(pthread_rwlock_trywrlock) P(pthread_rwlock_timedwrlock) P(pthread_rwlock_destroy)
extern pid_t p17_fork(void);
extern int p17_pthread_atfork(void (*)(void), void (*)(void), void (*)(void));
P(pthread_barrier_init) P(pthread_barrier_wait) P(pthread_barrier_destroy)

#define THREADS 8
#define ROUNDS 20000
static pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t nonempty, nonfull;
static pthread_rwlock_t rw;
static pthread_barrier_t bar;
static long counter, queue[4], queued, consumed, a_value, b_value;
static int serials, errors;
static void *count(void *x) { for (int i = 0; i < ROUNDS; i++) { p17_pthread_mutex_lock(&m); counter++; if (i % 100 == 0) sched_yield(); p17_pthread_mutex_unlock(&m); } return x; }
static void *producer(void *x) {
    for (long i = 1; i <= 5000; i++) {
        p17_pthread_mutex_lock(&m);
        while (queued == 4) p17_pthread_cond_wait(&nonfull, &m);
        queue[queued++] = i;
        p17_pthread_cond_signal(&nonempty);
        p17_pthread_mutex_unlock(&m);
    }
    return x;
}
static void *consumer(void *x) {
    for (int i = 0; i < 5000; i++) {
        p17_pthread_mutex_lock(&m);
        while (!queued) p17_pthread_cond_wait(&nonempty, &m);
        consumed += queue[--queued];
        p17_pthread_cond_signal(&nonfull);
        p17_pthread_mutex_unlock(&m);
    }
    return x;
}
static void *rwuser(void *x) {
    for (int i = 0; i < 5000; i++) {
        if ((i + (intptr_t)x) % 10 == 0) { p17_pthread_rwlock_wrlock(&rw); a_value++; sched_yield(); b_value++; }
        else { p17_pthread_rwlock_rdlock(&rw); if (a_value != b_value) __atomic_fetch_add(&errors, 1, __ATOMIC_RELAXED); }
        p17_pthread_rwlock_unlock(&rw);
    }
    return x;
}
static long phases[THREADS];
static void *barrier_user(void *x) {
    int me = (int)(intptr_t)x;
    for (int r = 0; r < 500; r++) {
        phases[me] = r;
        if (p17_pthread_barrier_wait(&bar) == PTHREAD_BARRIER_SERIAL_THREAD) __atomic_fetch_add(&serials, 1, __ATOMIC_RELAXED);
        for (int i = 0; i < THREADS; i++) if (phases[i] < r) __atomic_fetch_add(&errors, 1, __ATOMIC_RELAXED);
    }
    return x;
}
static void run(void *(*fn)(void *), int n) {
    pthread_t t[THREADS];
    for (int i = 0; i < n; i++) pthread_create(&t[i], NULL, fn, (void *)(intptr_t)i);
    for (int i = 0; i < n; i++) pthread_join(t[i], NULL);
}
static int order;
static void prepare(void) { order = 1; }
static void parent(void) { order = order * 10 + 2; }
static void child(void) { order = order * 10 + 3; }
static int cleaned;
static pthread_cond_t never;
static void unlock_it(void *p) { cleaned = p17_pthread_mutex_unlock(p) == 0; }
static void *cancel_me(void *x) {
    p17_pthread_mutex_lock(&m);
    pthread_cleanup_push(unlock_it, &m);
    for (;;) p17_pthread_cond_wait(&never, &m);
    pthread_cleanup_pop(0);
    return x;
}
static void *try_other(void *x) { return (void *)(intptr_t)p17_pthread_mutex_trylock(x); }
static void *unlock_other(void *x) { return (void *)(intptr_t)p17_pthread_mutex_unlock(x); }
static void *die_holding(void *x) { p17_pthread_mutex_lock(x); return NULL; }
static int in_thread(void *(*fn)(void *), void *arg) { pthread_t t; void *r; pthread_create(&t, NULL, fn, arg); pthread_join(t, &r); return (int)(intptr_t)r; }
static struct timespec after(clockid_t c, int ms) { struct timespec t; clock_gettime(c, &t); t.tv_nsec += ms * 1000000L; while (t.tv_nsec >= 1000000000) t.tv_nsec -= 1000000000, t.tv_sec++; return t; }

int main(void) {
    alarm(120);
    p17_pthread_cond_init(&nonempty, NULL); p17_pthread_cond_init(&nonfull, NULL); p17_pthread_rwlock_init(&rw, NULL);
    run(count, THREADS);
    CHECK(counter == THREADS * ROUNDS, "mutex counter %ld", counter);
    pthread_t p1, p2, c1, c2;
    pthread_create(&p1, NULL, producer, NULL); pthread_create(&c1, NULL, consumer, NULL); pthread_create(&p2, NULL, producer, NULL); pthread_create(&c2, NULL, consumer, NULL);
    pthread_join(p1, NULL); pthread_join(p2, NULL); pthread_join(c1, NULL); pthread_join(c2, NULL);
    CHECK(consumed == 2L * 5000 * 5001 / 2, "condition queue %ld", consumed);
    run(rwuser, THREADS);
    CHECK(!errors && a_value == b_value && a_value == THREADS * 500, "rwlock %d %ld", errors, a_value);
    p17_pthread_barrier_init(&bar, NULL, THREADS);
    run(barrier_user, THREADS);
    CHECK(!errors && serials == 500, "barrier %d %d", errors, serials);
    CHECK(!p17_pthread_barrier_destroy(&bar) && p17_pthread_barrier_init(&bar, NULL, 0) == EINVAL, "barrier destroy");

    pthread_mutexattr_t at; pthread_mutex_t x;
    p17_pthread_mutexattr_init(&at);
    CHECK(!p17_pthread_mutexattr_settype(&at, PTHREAD_MUTEX_RECURSIVE) && p17_pthread_mutexattr_settype(&at, 9) == EINVAL, "settype");
    p17_pthread_mutex_init(&x, &at);
    CHECK(!p17_pthread_mutex_lock(&x) && !p17_pthread_mutex_lock(&x) && !p17_pthread_mutex_trylock(&x), "recursive");
    CHECK(in_thread(try_other, &x) == EBUSY && in_thread(unlock_other, &x) == EPERM, "owned");
    CHECK(!p17_pthread_mutex_unlock(&x) && !p17_pthread_mutex_unlock(&x) && in_thread(try_other, &x) == EBUSY && !p17_pthread_mutex_unlock(&x) && p17_pthread_mutex_unlock(&x) == EPERM, "recursion depth");
    p17_pthread_mutexattr_settype(&at, PTHREAD_MUTEX_ERRORCHECK); p17_pthread_mutex_init(&x, &at);
    CHECK(!p17_pthread_mutex_lock(&x) && p17_pthread_mutex_lock(&x) == EDEADLK && p17_pthread_mutex_destroy(&x) == EBUSY, "errorcheck");
    struct timespec soon = after(CLOCK_REALTIME, 30), bad = {0, -1};
    pthread_mutex_t plain = PTHREAD_MUTEX_INITIALIZER;
    p17_pthread_mutex_lock(&plain);
    CHECK(p17_pthread_mutex_timedlock(&plain, &soon) == ETIMEDOUT && p17_pthread_mutex_timedlock(&plain, &bad) == EINVAL, "timedlock");
    p17_pthread_mutex_unlock(&plain);
    for (int pi = 0; pi < 2; pi++) {                  /* robust, without and with priority inheritance */
        p17_pthread_mutexattr_init(&at); p17_pthread_mutexattr_setrobust(&at, 1);
        if (pi) CHECK(!p17_pthread_mutexattr_setprotocol(&at, PTHREAD_PRIO_INHERIT), "protocol");
        p17_pthread_mutex_init(&x, &at);
        in_thread(die_holding, &x);
        int r = p17_pthread_mutex_lock(&x);
        CHECK(r == EOWNERDEAD, "robust owner died (%d): %d", pi, r);
        CHECK(!p17_pthread_mutex_consistent(&x) && !p17_pthread_mutex_unlock(&x) && !p17_pthread_mutex_lock(&x) && !p17_pthread_mutex_unlock(&x), "consistent");
        in_thread(die_holding, &x);
        CHECK(p17_pthread_mutex_lock(&x) == EOWNERDEAD && !p17_pthread_mutex_unlock(&x) && p17_pthread_mutex_lock(&x) == ENOTRECOVERABLE, "not recoverable (%d)", pi);
    }
    p17_pthread_mutexattr_init(&at); p17_pthread_mutexattr_setprotocol(&at, PTHREAD_PRIO_INHERIT); p17_pthread_mutex_init(&m, &at);
    counter = 0; run(count, THREADS);
    CHECK(counter == THREADS * ROUNDS, "priority-inheritance counter %ld", counter);
    p17_pthread_mutex_init(&m, NULL);

    pthread_condattr_t ca; pthread_cond_t cv;
    p17_pthread_condattr_init(&ca); p17_pthread_condattr_setclock(&ca, CLOCK_MONOTONIC); p17_pthread_cond_init(&cv, &ca);
    p17_pthread_mutex_lock(&m);
    soon = after(CLOCK_MONOTONIC, 60);
    CHECK(p17_pthread_cond_timedwait(&cv, &m, &soon) == ETIMEDOUT, "cond timedwait");
    struct timespec now; clock_gettime(CLOCK_MONOTONIC, &now);
    CHECK(now.tv_sec > soon.tv_sec || (now.tv_sec == soon.tv_sec && now.tv_nsec >= soon.tv_nsec), "not early");
    p17_pthread_mutex_unlock(&m);

    p17_pthread_cond_init(&never, NULL);
    pthread_t t; void *res;
    pthread_create(&t, NULL, cancel_me, NULL);
    usleep(50000);
    pthread_cancel(t); pthread_join(t, &res);
    CHECK(res == PTHREAD_CANCELED && cleaned, "cancellation in cond_wait: %d", cleaned);
    CHECK(!p17_pthread_mutex_trylock(&m) && !p17_pthread_mutex_unlock(&m), "mutex free after cancel");

    CHECK(!p17_pthread_rwlock_rdlock(&rw) && !p17_pthread_rwlock_tryrdlock(&rw) && p17_pthread_rwlock_trywrlock(&rw) == EBUSY, "readers");
    soon = after(CLOCK_REALTIME, 20);
    CHECK(p17_pthread_rwlock_timedwrlock(&rw, &soon) == ETIMEDOUT && p17_pthread_rwlock_destroy(&rw) == EBUSY, "timed writer");
    p17_pthread_rwlock_unlock(&rw); p17_pthread_rwlock_unlock(&rw);
    CHECK(!p17_pthread_rwlock_wrlock(&rw) && p17_pthread_rwlock_wrlock(&rw) == EDEADLK && !p17_pthread_rwlock_unlock(&rw) && p17_pthread_rwlock_unlock(&rw) == EPERM, "writer");

    /* process-shared mutex across fork */
    struct { pthread_mutex_t m; long n; } *sh = mmap(NULL, 4096, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    p17_pthread_mutexattr_init(&at); p17_pthread_mutexattr_setpshared(&at, PTHREAD_PROCESS_SHARED); p17_pthread_mutex_init(&sh->m, &at);
    pid_t pid = fork();
    for (int i = 0; i < ROUNDS; i++) { p17_pthread_mutex_lock(&sh->m); sh->n++; if (i % 50 == 0) sched_yield(); p17_pthread_mutex_unlock(&sh->m); }
    if (!pid) _exit(0);
    waitpid(pid, NULL, 0);
    CHECK(sh->n == 2 * ROUNDS, "shared mutex %ld", sh->n);
    /* fork handlers, and the thread id cached by the mutex code must not survive a fork */
    CHECK(!p17_pthread_atfork(prepare, parent, child), "atfork");
    pid = p17_fork();
    if (!pid) {
        p17_pthread_mutexattr_init(&at); p17_pthread_mutexattr_settype(&at, PTHREAD_MUTEX_ERRORCHECK); p17_pthread_mutex_init(&x, &at);
        _exit(order == 13 && !p17_pthread_mutex_lock(&x) && !p17_pthread_mutex_unlock(&x) && *(uint32_t *)&x == 0 ? 0 : 1);
    }
    int st; waitpid(pid, &st, 0);
    CHECK(st == 0 && order == 12, "fork handlers: child %d, parent order %d", st, order);
    DONE();
}
