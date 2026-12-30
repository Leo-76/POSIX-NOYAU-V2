/* Thread synchronisation on Linux futexes: mutexes, condition variables, read-write locks, barriers
 * and their attribute objects. Threads themselves (pthread_create and friends) are the host's.
 * Priority protection (PTHREAD_PRIO_PROTECT) is not supported. */
#include <errno.h>
#include <limits.h>
#include <linux/futex.h>
#include <pthread.h>
#include <signal.h>
#include <stdint.h>
#include <string.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>

#define WAITERS 0x80000000u
#define TID_MASK 0x3fffffffu
static __thread uint32_t my_tid;
static uint32_t self(void) { if (!my_tid) my_tid = (uint32_t)syscall(SYS_gettid); return my_tid; }
static int futex_wait(uint32_t *at, uint32_t value, const struct timespec *abs, clockid_t clock, int shared) {
    int op = FUTEX_WAIT_BITSET | (shared ? 0 : FUTEX_PRIVATE_FLAG) | (abs && clock == CLOCK_REALTIME ? FUTEX_CLOCK_REALTIME : 0);
    int saved = errno;
    int err = syscall(SYS_futex, at, op, value, abs, NULL, FUTEX_BITSET_MATCH_ANY) ? errno : 0;
    errno = saved;
    return err;
}
static void futex_wake(uint32_t *at, int n, int shared) { syscall(SYS_futex, at, FUTEX_WAKE | (shared ? 0 : FUTEX_PRIVATE_FLAG), n); }
static int bad_time(const struct timespec *t) { return t->tv_nsec < 0 || t->tv_nsec >= 1000000000; }
static int forked_registered;
static void forget_tid(void) { my_tid = 0; }

/* ---- mutex ---- */
typedef struct {
    uint32_t word;        /* owner's thread id, plus WAITERS */
    uint32_t count;       /* recursion depth */
    uint32_t state;       /* robust: 0 consistent, 1 owner died, 2 not recoverable */
    uint32_t protocol;
    int32_t type;         /* offset 16, where the host's static initialisers put the type */
    uint32_t robust, shared, ceiling;
} Mutex;
_Static_assert(sizeof(Mutex) <= sizeof(pthread_mutex_t), "mutex size");

int pthread_mutex_init(pthread_mutex_t *restrict mm, const pthread_mutexattr_t *restrict aa);
static int owner_dead(uint32_t tid) {
    int saved = errno;
    int dead = syscall(SYS_tkill, tid, 0) == -1 && errno == ESRCH;
    errno = saved;
    return dead;
}
static int lock(Mutex *m, const struct timespec *abs, int try) {
    if (!forked_registered) { forked_registered = 1; pthread_atfork(NULL, NULL, forget_tid);  /* the child has a new thread id */ }
    uint32_t me = self(), v = 0;
    if (m->robust && __atomic_load_n(&m->state, __ATOMIC_ACQUIRE) == 2) return ENOTRECOVERABLE;
    if (__atomic_compare_exchange_n(&m->word, &v, me, 0, __ATOMIC_ACQUIRE, __ATOMIC_RELAXED)) goto got;
    if ((v & TID_MASK) == me) {
        if (m->type == PTHREAD_MUTEX_RECURSIVE) { if (m->count == UINT_MAX) return EAGAIN; m->count++; return 0; }
        if (m->type == PTHREAD_MUTEX_ERRORCHECK) return try ? EBUSY : EDEADLK;
    }
    if (m->protocol == PTHREAD_PRIO_INHERIT) {
        if (try) goto busy;
        if (abs && bad_time(abs)) return EINVAL;
        int saved = errno;
        while (syscall(SYS_futex, &m->word, FUTEX_LOCK_PI | (m->shared ? 0 : FUTEX_PRIVATE_FLAG), 0, abs)) {
            if (errno == EINTR || errno == EAGAIN) continue;
            int err = errno;
            errno = saved;
            if (err == ESRCH && m->robust) goto busy;          /* the owner died: fall back to stealing */
            if (err == ESRCH || err == EDEADLK) { if (m->type == PTHREAD_MUTEX_NORMAL) { for (;;) pause(); } return EDEADLK; }
            return err;
        }
        errno = saved;
        goto got;
    }
busy:
    for (;;) {
        v = __atomic_load_n(&m->word, __ATOMIC_RELAXED);
        if (!(v & TID_MASK)) {
            /* other threads may still be asleep: keep the waiters bit */
            if (__atomic_compare_exchange_n(&m->word, &v, me | (try ? v & WAITERS : WAITERS), 0, __ATOMIC_ACQUIRE, __ATOMIC_RELAXED)) goto got;
            continue;
        }
        if (m->robust && owner_dead(v & TID_MASK)) {
            if (!__atomic_compare_exchange_n(&m->word, &v, me | (v & WAITERS), 0, __ATOMIC_ACQUIRE, __ATOMIC_RELAXED)) continue;
            __atomic_store_n(&m->state, 1, __ATOMIC_RELEASE);
            m->count = 1;
            return EOWNERDEAD;
        }
        if (try) return EBUSY;
        if (abs && bad_time(abs)) return EINVAL;
        if (!(v & WAITERS) && !__atomic_compare_exchange_n(&m->word, &v, v | WAITERS, 0, __ATOMIC_RELAXED, __ATOMIC_RELAXED)) continue;
        struct timespec slice;
        const struct timespec *until = abs;
        if (m->robust) {                             /* wake regularly to notice a dead owner */
            clock_gettime(CLOCK_REALTIME, &slice);
            slice.tv_nsec += 10000000;
            if (slice.tv_nsec >= 1000000000) slice.tv_nsec -= 1000000000, slice.tv_sec++;
            if (!abs || abs->tv_sec > slice.tv_sec || (abs->tv_sec == slice.tv_sec && abs->tv_nsec > slice.tv_nsec)) until = &slice;
        }
        if (futex_wait(&m->word, v | WAITERS, until, CLOCK_REALTIME, m->shared) == ETIMEDOUT && until == abs && abs) return ETIMEDOUT;
        if (m->robust && __atomic_load_n(&m->state, __ATOMIC_ACQUIRE) == 2) return ENOTRECOVERABLE;
    }
got:
    if (m->robust && m->state == 2) {
        __atomic_store_n(&m->word, 0, __ATOMIC_RELEASE);
        futex_wake(&m->word, INT_MAX, m->shared);
        return ENOTRECOVERABLE;
    }
    m->count = 1;
    return 0;
}
int pthread_mutex_lock(pthread_mutex_t *m) { return lock((Mutex *)m, NULL, 0); }
int pthread_mutex_trylock(pthread_mutex_t *m) { return lock((Mutex *)m, NULL, 1); }
int pthread_mutex_timedlock(pthread_mutex_t *restrict m, const struct timespec *restrict abs) { return lock((Mutex *)m, abs, 0); }
int pthread_mutex_unlock(pthread_mutex_t *mm) {
    Mutex *m = (Mutex *)mm;
    uint32_t me = self(), v = __atomic_load_n(&m->word, __ATOMIC_RELAXED);
    if ((v & TID_MASK) != me) {
        if (m->type != PTHREAD_MUTEX_NORMAL || m->robust || !(v & TID_MASK)) return EPERM;
    } else if (m->type == PTHREAD_MUTEX_RECURSIVE && m->count > 1) { m->count--; return 0; }
    int wake_all = 0;
    if (m->robust && m->state == 1) __atomic_store_n(&m->state, 2, __ATOMIC_RELEASE), wake_all = 1;
    m->count = 0;
    if (m->protocol == PTHREAD_PRIO_INHERIT) {
        v = me;
        if (!__atomic_compare_exchange_n(&m->word, &v, 0, 0, __ATOMIC_RELEASE, __ATOMIC_RELAXED))
            syscall(SYS_futex, &m->word, FUTEX_UNLOCK_PI | (m->shared ? 0 : FUTEX_PRIVATE_FLAG));
    } else if (__atomic_exchange_n(&m->word, 0, __ATOMIC_RELEASE) & WAITERS) futex_wake(&m->word, wake_all ? INT_MAX : 1, m->shared);
    return 0;
}
int pthread_mutex_consistent(pthread_mutex_t *mm) {
    Mutex *m = (Mutex *)mm;
    if (!m->robust || m->state != 1) return EINVAL;
    __atomic_store_n(&m->state, 0, __ATOMIC_RELEASE);
    return 0;
}
int pthread_mutex_destroy(pthread_mutex_t *m) { return __atomic_load_n(&((Mutex *)m)->word, __ATOMIC_RELAXED) & TID_MASK ? EBUSY : 0; }
int pthread_mutex_getprioceiling(const pthread_mutex_t *restrict m, int *restrict ceiling) { (void)m; (void)ceiling; return EINVAL; }
int pthread_mutex_setprioceiling(pthread_mutex_t *restrict m, int ceiling, int *restrict old) { (void)m; (void)ceiling; (void)old; return EINVAL; }

typedef struct { uint8_t type, shared, robust, protocol; } MutexAttr;    /* must fit 4 bytes */
_Static_assert(sizeof(MutexAttr) <= sizeof(pthread_mutexattr_t), "attr size");
int pthread_mutex_init(pthread_mutex_t *restrict mm, const pthread_mutexattr_t *restrict aa) {
    Mutex *m = (Mutex *)mm;
    memset(mm, 0, sizeof *mm);
    if (aa) { const MutexAttr *a = (const MutexAttr *)aa; m->type = a->type; m->shared = a->shared; m->robust = a->robust; m->protocol = a->protocol; }
    return 0;
}
int pthread_mutexattr_init(pthread_mutexattr_t *a) { memset(a, 0, sizeof *a); return 0; }
int pthread_mutexattr_destroy(pthread_mutexattr_t *a) { (void)a; return 0; }
#define ATTR_FIELD(prefix, Type, field, lo, hi) \
    int prefix##_set##field(prefix##_t *a, int v) { if (v < (lo) || v > (hi)) return EINVAL; ((Type *)a)->field = (uint8_t)v; return 0; } \
    int prefix##_get##field(const prefix##_t *restrict a, int *restrict v) { *v = ((const Type *)a)->field; return 0; }
ATTR_FIELD(pthread_mutexattr, MutexAttr, type, 0, PTHREAD_MUTEX_ERRORCHECK)
ATTR_FIELD(pthread_mutexattr, MutexAttr, robust, 0, 1)
int pthread_mutexattr_setpshared(pthread_mutexattr_t *a, int v) { if (v != PTHREAD_PROCESS_PRIVATE && v != PTHREAD_PROCESS_SHARED) return EINVAL; ((MutexAttr *)a)->shared = (uint8_t)v; return 0; }
int pthread_mutexattr_getpshared(const pthread_mutexattr_t *restrict a, int *restrict v) { *v = ((const MutexAttr *)a)->shared; return 0; }
int pthread_mutexattr_setprotocol(pthread_mutexattr_t *a, int v) {
    if (v == PTHREAD_PRIO_PROTECT) return ENOTSUP;
    if (v != PTHREAD_PRIO_NONE && v != PTHREAD_PRIO_INHERIT) return EINVAL;
    ((MutexAttr *)a)->protocol = (uint8_t)v;
    return 0;
}
int pthread_mutexattr_getprotocol(const pthread_mutexattr_t *restrict a, int *restrict v) { *v = ((const MutexAttr *)a)->protocol; return 0; }
int pthread_mutexattr_setprioceiling(pthread_mutexattr_t *a, int v) { (void)a; (void)v; return ENOTSUP; }
int pthread_mutexattr_getprioceiling(const pthread_mutexattr_t *restrict a, int *restrict v) { (void)a; (void)v; return ENOTSUP; }

/* ---- condition variables ---- */
typedef struct { uint32_t seq, shared, clock; } Cond;
typedef struct { uint8_t shared, clock; } CondAttr;
int pthread_cond_init(pthread_cond_t *restrict cc, const pthread_condattr_t *restrict aa) {
    memset(cc, 0, sizeof *cc);
    if (aa) { Cond *c = (Cond *)cc; c->shared = ((const CondAttr *)aa)->shared; c->clock = ((const CondAttr *)aa)->clock; }
    return 0;
}
int pthread_cond_destroy(pthread_cond_t *c) { (void)c; return 0; }
static void relock(pthread_mutex_t **m) { if (*m) pthread_mutex_lock(*m); }
static int cond_wait(pthread_cond_t *cc, pthread_mutex_t *m, const struct timespec *abs, clockid_t clock) {
    Cond *c = (Cond *)cc;
    if (abs && bad_time(abs)) return EINVAL;
    uint32_t seq = __atomic_load_n(&c->seq, __ATOMIC_ACQUIRE);
    int err = pthread_mutex_unlock(m);
    if (err) return err;
    int result = 0;
    {
        /* if the thread is cancelled here the mutex is taken back before its cleanup handlers run */
        __attribute__((cleanup(relock))) pthread_mutex_t *held = m;
        for (;;) {
            pthread_testcancel();
            /* the futex call is not a cancellation point, so sleep in slices */
            struct timespec slice;
            clock_gettime(clock, &slice);
            slice.tv_nsec += 20000000;
            if (slice.tv_nsec >= 1000000000) slice.tv_nsec -= 1000000000, slice.tv_sec++;
            int last = abs && (abs->tv_sec < slice.tv_sec || (abs->tv_sec == slice.tv_sec && abs->tv_nsec <= slice.tv_nsec));
            int w = futex_wait(&c->seq, seq, last ? abs : &slice, clock, c->shared);
            if (w == ETIMEDOUT && !last) continue;
            if (w == ETIMEDOUT) result = ETIMEDOUT;
            break;
        }
        pthread_testcancel();
        held = NULL;
    }
    int rc = pthread_mutex_lock(m);
    return rc ? rc : result;
}
int pthread_cond_wait(pthread_cond_t *restrict c, pthread_mutex_t *restrict m) { return cond_wait(c, m, NULL, CLOCK_MONOTONIC); }
int pthread_cond_timedwait(pthread_cond_t *restrict c, pthread_mutex_t *restrict m, const struct timespec *restrict abs) {
    return cond_wait(c, m, abs, (clockid_t)((Cond *)c)->clock);
}
int pthread_cond_signal(pthread_cond_t *cc) { Cond *c = (Cond *)cc; __atomic_fetch_add(&c->seq, 1, __ATOMIC_RELEASE); futex_wake(&c->seq, 1, c->shared); return 0; }
int pthread_cond_broadcast(pthread_cond_t *cc) { Cond *c = (Cond *)cc; __atomic_fetch_add(&c->seq, 1, __ATOMIC_RELEASE); futex_wake(&c->seq, INT_MAX, c->shared); return 0; }
int pthread_condattr_init(pthread_condattr_t *a) { memset(a, 0, sizeof *a); return 0; }
int pthread_condattr_destroy(pthread_condattr_t *a) { (void)a; return 0; }
int pthread_condattr_setpshared(pthread_condattr_t *a, int v) { if (v != 0 && v != 1) return EINVAL; ((CondAttr *)a)->shared = (uint8_t)v; return 0; }
int pthread_condattr_getpshared(const pthread_condattr_t *restrict a, int *restrict v) { *v = ((const CondAttr *)a)->shared; return 0; }
int pthread_condattr_setclock(pthread_condattr_t *a, clockid_t v) { if (v != CLOCK_REALTIME && v != CLOCK_MONOTONIC) return EINVAL; ((CondAttr *)a)->clock = (uint8_t)v; return 0; }
int pthread_condattr_getclock(const pthread_condattr_t *restrict a, clockid_t *restrict v) { *v = ((const CondAttr *)a)->clock; return 0; }

/* ---- read-write locks: readers have preference, so recursive read locks cannot deadlock ---- */
#define WRITER 0xffffffffu
typedef struct { uint32_t state, seq, writer, shared; } Rwlock;       /* state: number of readers, or WRITER */
_Static_assert(sizeof(Rwlock) <= sizeof(pthread_rwlock_t), "rwlock size");
int pthread_rwlock_init(pthread_rwlock_t *restrict ll, const pthread_rwlockattr_t *restrict a) {
    memset(ll, 0, sizeof *ll);
    if (a) { int v; memcpy(&v, a, sizeof v); ((Rwlock *)ll)->shared = (uint32_t)v; }
    return 0;
}
int pthread_rwlock_destroy(pthread_rwlock_t *l) { return ((Rwlock *)l)->state ? EBUSY : 0; }
static int rw_lock(Rwlock *l, int write, const struct timespec *abs, int try) {
    for (;;) {
        uint32_t seq = __atomic_load_n(&l->seq, __ATOMIC_ACQUIRE), s = __atomic_load_n(&l->state, __ATOMIC_ACQUIRE);
        if (write ? s == 0 : s != WRITER) {
            if (!write && s == WRITER - 1) return EAGAIN;
            if (!__atomic_compare_exchange_n(&l->state, &s, write ? WRITER : s + 1, 0, __ATOMIC_ACQUIRE, __ATOMIC_RELAXED)) continue;
            if (write) l->writer = self();
            return 0;
        }
        if (s == WRITER && l->writer == self()) return try ? EBUSY : EDEADLK;
        if (try) return EBUSY;
        if (abs && bad_time(abs)) return EINVAL;
        if (futex_wait(&l->seq, seq, abs, CLOCK_REALTIME, (int)l->shared) == ETIMEDOUT) return ETIMEDOUT;
    }
}
int pthread_rwlock_rdlock(pthread_rwlock_t *l) { return rw_lock((Rwlock *)l, 0, NULL, 0); }
int pthread_rwlock_wrlock(pthread_rwlock_t *l) { return rw_lock((Rwlock *)l, 1, NULL, 0); }
int pthread_rwlock_tryrdlock(pthread_rwlock_t *l) { return rw_lock((Rwlock *)l, 0, NULL, 1); }
int pthread_rwlock_trywrlock(pthread_rwlock_t *l) { return rw_lock((Rwlock *)l, 1, NULL, 1); }
int pthread_rwlock_timedrdlock(pthread_rwlock_t *restrict l, const struct timespec *restrict t) { return rw_lock((Rwlock *)l, 0, t, 0); }
int pthread_rwlock_timedwrlock(pthread_rwlock_t *restrict l, const struct timespec *restrict t) { return rw_lock((Rwlock *)l, 1, t, 0); }
int pthread_rwlock_unlock(pthread_rwlock_t *ll) {
    Rwlock *l = (Rwlock *)ll;
    uint32_t s = __atomic_load_n(&l->state, __ATOMIC_RELAXED);
    if (!s) return EPERM;
    if (s == WRITER) {
        if (l->writer != self()) return EPERM;
        l->writer = 0;
        __atomic_store_n(&l->state, 0, __ATOMIC_RELEASE);
    } else if (__atomic_sub_fetch(&l->state, 1, __ATOMIC_RELEASE)) return 0;
    __atomic_fetch_add(&l->seq, 1, __ATOMIC_RELEASE);
    futex_wake(&l->seq, INT_MAX, (int)l->shared);
    return 0;
}
int pthread_rwlockattr_init(pthread_rwlockattr_t *a) { memset(a, 0, sizeof *a); return 0; }
int pthread_rwlockattr_destroy(pthread_rwlockattr_t *a) { (void)a; return 0; }
int pthread_rwlockattr_setpshared(pthread_rwlockattr_t *a, int v) { if (v != 0 && v != 1) return EINVAL; memcpy(a, &v, sizeof v); return 0; }
int pthread_rwlockattr_getpshared(const pthread_rwlockattr_t *restrict a, int *restrict v) { memcpy(v, a, sizeof *v); return 0; }

/* ---- barriers ---- */
typedef struct { uint32_t needed, arrived, phase, inside, guard, shared; } Barrier;
_Static_assert(sizeof(Barrier) <= sizeof(pthread_barrier_t), "barrier size");
int pthread_barrier_init(pthread_barrier_t *restrict bb, const pthread_barrierattr_t *restrict a, unsigned n) {
    if (!n || n > INT_MAX) return EINVAL;
    memset(bb, 0, sizeof *bb);
    Barrier *b = (Barrier *)bb;
    b->needed = n;
    if (a) { int v; memcpy(&v, a, sizeof v); b->shared = (uint32_t)v; }
    return 0;
}
static void guard_lock(Barrier *b) { while (__atomic_exchange_n(&b->guard, 1, __ATOMIC_ACQUIRE)) sched_yield(); }
static void guard_unlock(Barrier *b) { __atomic_store_n(&b->guard, 0, __ATOMIC_RELEASE); }
int pthread_barrier_wait(pthread_barrier_t *bb) {
    Barrier *b = (Barrier *)bb;
    guard_lock(b);
    __atomic_fetch_add(&b->inside, 1, __ATOMIC_RELAXED);
    uint32_t phase = __atomic_load_n(&b->phase, __ATOMIC_RELAXED);
    int result = 0;
    if (++b->arrived == b->needed) {
        b->arrived = 0;
        __atomic_fetch_add(&b->phase, 1, __ATOMIC_RELEASE);
        guard_unlock(b);
        futex_wake(&b->phase, INT_MAX, (int)b->shared);
        result = PTHREAD_BARRIER_SERIAL_THREAD;
    } else {
        guard_unlock(b);
        while (__atomic_load_n(&b->phase, __ATOMIC_ACQUIRE) == phase) futex_wait(&b->phase, phase, NULL, CLOCK_REALTIME, (int)b->shared);
    }
    __atomic_fetch_sub(&b->inside, 1, __ATOMIC_RELEASE);
    return result;
}
int pthread_barrier_destroy(pthread_barrier_t *bb) {
    Barrier *b = (Barrier *)bb;
    if (b->arrived) return EBUSY;
    while (__atomic_load_n(&b->inside, __ATOMIC_ACQUIRE)) sched_yield();   /* let released threads leave */
    return 0;
}
int pthread_barrierattr_init(pthread_barrierattr_t *a) { memset(a, 0, sizeof *a); return 0; }
int pthread_barrierattr_destroy(pthread_barrierattr_t *a) { (void)a; return 0; }
int pthread_barrierattr_setpshared(pthread_barrierattr_t *a, int v) { if (v != 0 && v != 1) return EINVAL; memcpy(a, &v, sizeof v); return 0; }
int pthread_barrierattr_getpshared(const pthread_barrierattr_t *restrict a, int *restrict v) { memcpy(v, a, sizeof *v); return 0; }

/* ---- small ones ---- */
int pthread_equal(pthread_t a, pthread_t b) { return a == b; }
static int concurrency;
int pthread_getconcurrency(void) { return concurrency; }
int pthread_setconcurrency(int n) { if (n < 0) return EINVAL; concurrency = n; return 0; }
