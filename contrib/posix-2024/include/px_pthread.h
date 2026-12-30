/* <pthread.h>; every function is prefixed with px_. */
#ifndef PX_PTHREAD_H
#define PX_PTHREAD_H

#include <px_sync_types.h>
#include <pthread.h>
#include <time.h>

int px_futex_wait(void *addr, unsigned expected, clockid_t clock, const struct timespec *deadline);
void px_futex_wake(void *addr, int count);
int px_thread_id(void);
int px_keys_arm(void);
int px_pthread_barrier_destroy(px_pthread_barrier_t *b);
int px_pthread_barrier_init(px_pthread_barrier_t *restrict b, const px_pthread_barrierattr_t *restrict a, unsigned count);
int px_pthread_barrier_wait(px_pthread_barrier_t *b);
int px_pthread_barrierattr_destroy(px_pthread_barrierattr_t *a);
int px_pthread_barrierattr_getpshared(const px_pthread_barrierattr_t *restrict a, int *restrict value);
int px_pthread_barrierattr_init(px_pthread_barrierattr_t *a);
int px_pthread_barrierattr_setpshared(px_pthread_barrierattr_t *a, int value);
int px_pthread_cond_broadcast(px_pthread_cond_t *c);
int px_pthread_cond_clockwait(px_pthread_cond_t *restrict c, px_pthread_mutex_t *restrict m, clockid_t clock, const struct timespec *restrict deadline);
int px_pthread_cond_destroy(px_pthread_cond_t *a);
int px_pthread_cond_init(px_pthread_cond_t *restrict c, const px_pthread_condattr_t *restrict a);
int px_pthread_cond_signal(px_pthread_cond_t *c);
int px_pthread_cond_timedwait(px_pthread_cond_t *restrict c, px_pthread_mutex_t *restrict m, const struct timespec *restrict deadline);
int px_pthread_cond_wait(px_pthread_cond_t *restrict c, px_pthread_mutex_t *restrict m);
int px_pthread_condattr_destroy(px_pthread_condattr_t *a);
int px_pthread_condattr_getclock(const px_pthread_condattr_t *restrict a, clockid_t *restrict value);
int px_pthread_condattr_getpshared(const px_pthread_condattr_t *restrict a, int *restrict value);
int px_pthread_condattr_init(px_pthread_condattr_t *a);
int px_pthread_condattr_setclock(px_pthread_condattr_t *a, clockid_t value);
int px_pthread_condattr_setpshared(px_pthread_condattr_t *a, int value);
void *px_pthread_getspecific(px_pthread_key_t key);
int px_pthread_key_create(px_pthread_key_t *key, void (*destructor)(void *));
int px_pthread_key_delete(px_pthread_key_t key);
int px_pthread_mutex_clocklock(px_pthread_mutex_t *restrict m, clockid_t clock, const struct timespec *restrict deadline);
int px_pthread_mutex_consistent(px_pthread_mutex_t *m);
int px_pthread_mutex_destroy(px_pthread_mutex_t *m);
int px_pthread_mutex_getprioceiling(const px_pthread_mutex_t *restrict m, int *restrict ceiling);
int px_pthread_mutex_init(px_pthread_mutex_t *restrict m, const px_pthread_mutexattr_t *restrict a);
int px_pthread_mutex_lock(px_pthread_mutex_t *m);
int px_pthread_mutex_setprioceiling(px_pthread_mutex_t *restrict m, int ceiling, int *restrict old);
int px_pthread_mutex_timedlock(px_pthread_mutex_t *restrict m, const struct timespec *restrict deadline);
int px_pthread_mutex_trylock(px_pthread_mutex_t *m);
int px_pthread_mutex_unlock(px_pthread_mutex_t *m);
int px_pthread_mutexattr_destroy(px_pthread_mutexattr_t *a);
int px_pthread_mutexattr_getprioceiling(const px_pthread_mutexattr_t *restrict a, int *restrict value);
int px_pthread_mutexattr_getprotocol(const px_pthread_mutexattr_t *restrict a, int *restrict value);
int px_pthread_mutexattr_getpshared(const px_pthread_mutexattr_t *restrict a, int *restrict value);
int px_pthread_mutexattr_getrobust(const px_pthread_mutexattr_t *restrict a, int *restrict value);
int px_pthread_mutexattr_gettype(const px_pthread_mutexattr_t *restrict a, int *restrict value);
int px_pthread_mutexattr_init(px_pthread_mutexattr_t *a);
int px_pthread_mutexattr_setprioceiling(px_pthread_mutexattr_t *a, int value);
int px_pthread_mutexattr_setprotocol(px_pthread_mutexattr_t *a, int value);
int px_pthread_mutexattr_setpshared(px_pthread_mutexattr_t *a, int value);
int px_pthread_mutexattr_setrobust(px_pthread_mutexattr_t *a, int value);
int px_pthread_mutexattr_settype(px_pthread_mutexattr_t *a, int value);
int px_pthread_once(px_pthread_once_t *once, void (*init)(void));
int px_pthread_rwlock_clockrdlock(px_pthread_rwlock_t *restrict l, clockid_t clock, const struct timespec *restrict deadline);
int px_pthread_rwlock_clockwrlock(px_pthread_rwlock_t *restrict l, clockid_t clock, const struct timespec *restrict deadline);
int px_pthread_rwlock_destroy(px_pthread_rwlock_t *l);
int px_pthread_rwlock_init(px_pthread_rwlock_t *restrict l, const px_pthread_rwlockattr_t *restrict a);
int px_pthread_rwlock_rdlock(px_pthread_rwlock_t *l);
int px_pthread_rwlock_timedrdlock(px_pthread_rwlock_t *restrict l, const struct timespec *restrict deadline);
int px_pthread_rwlock_timedwrlock(px_pthread_rwlock_t *restrict l, const struct timespec *restrict deadline);
int px_pthread_rwlock_tryrdlock(px_pthread_rwlock_t *l);
int px_pthread_rwlock_trywrlock(px_pthread_rwlock_t *l);
int px_pthread_rwlock_unlock(px_pthread_rwlock_t *l);
int px_pthread_rwlock_wrlock(px_pthread_rwlock_t *l);
int px_pthread_rwlockattr_destroy(px_pthread_rwlockattr_t *a);
int px_pthread_rwlockattr_getpshared(const px_pthread_rwlockattr_t *restrict a, int *restrict value);
int px_pthread_rwlockattr_init(px_pthread_rwlockattr_t *a);
int px_pthread_rwlockattr_setpshared(px_pthread_rwlockattr_t *a, int value);
int px_pthread_setspecific(px_pthread_key_t key, const void *value);
int px_pthread_spin_destroy(px_pthread_spinlock_t *s);
int px_pthread_spin_init(px_pthread_spinlock_t *s, int pshared);
int px_pthread_spin_lock(px_pthread_spinlock_t *s);
int px_pthread_spin_trylock(px_pthread_spinlock_t *s);
int px_pthread_spin_unlock(px_pthread_spinlock_t *s);

#endif
