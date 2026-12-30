/* <threads.h>; every function is prefixed with px_. */
#ifndef PX_THREADS_H
#define PX_THREADS_H

#include <px_sync_types.h>
#include <threads.h>
#include <time.h>

void px_call_once(px_pthread_once_t *flag, void (*func)(void));
int px_cnd_broadcast(px_pthread_cond_t *c);
void px_cnd_destroy(px_pthread_cond_t *c);
int px_cnd_init(px_pthread_cond_t *c);
int px_cnd_signal(px_pthread_cond_t *c);
int px_cnd_timedwait(px_pthread_cond_t *restrict c, px_pthread_mutex_t *restrict m, const struct timespec *restrict deadline);
int px_cnd_wait(px_pthread_cond_t *c, px_pthread_mutex_t *m);
void px_mtx_destroy(px_pthread_mutex_t *m);
int px_mtx_init(px_pthread_mutex_t *m, int type);
int px_mtx_lock(px_pthread_mutex_t *m);
int px_mtx_timedlock(px_pthread_mutex_t *restrict m, const struct timespec *restrict deadline);
int px_mtx_trylock(px_pthread_mutex_t *m);
int px_mtx_unlock(px_pthread_mutex_t *m);
int px_thrd_create(thrd_t *thread, thrd_start_t func, void *arg);
thrd_t px_thrd_current(void);
int px_thrd_detach(thrd_t thread);
int px_thrd_equal(thrd_t a, thrd_t b);
_Noreturn void px_thrd_exit(int result);
int px_thrd_join(thrd_t thread, int *result);
int px_thrd_sleep(const struct timespec *duration, struct timespec *remaining);
void px_thrd_yield(void);
int px_tss_create(px_pthread_key_t *key, tss_dtor_t destructor);
void px_tss_delete(px_pthread_key_t key);
void * px_tss_get(px_pthread_key_t key);
int px_tss_set(px_pthread_key_t key, void *value);

#endif
