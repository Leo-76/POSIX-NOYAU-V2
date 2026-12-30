/* <semaphore.h>; every function is prefixed with px_. */
#ifndef PX_SEMAPHORE_H
#define PX_SEMAPHORE_H

#include <px_sync_types.h>
#include <semaphore.h>
#include <time.h>

int px_sem_clockwait(px_sem_t *restrict s, clockid_t clock, const struct timespec *restrict deadline);
int px_sem_close(px_sem_t *s);
int px_sem_destroy(px_sem_t *s);
int px_sem_getvalue(px_sem_t *restrict s, int *restrict value);
int px_sem_init(px_sem_t *s, int pshared, unsigned value);
px_sem_t *px_sem_open(const char *name, int flags, ...);
int px_sem_post(px_sem_t *s);
int px_sem_timedwait(px_sem_t *restrict s, const struct timespec *restrict deadline);
int px_sem_trywait(px_sem_t *s);
int px_sem_unlink(const char *name);
int px_sem_wait(px_sem_t *s);

#endif
