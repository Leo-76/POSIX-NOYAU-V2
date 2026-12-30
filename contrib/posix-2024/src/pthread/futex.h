#ifndef PX_FUTEX_H
#define PX_FUTEX_H

#include <time.h>

/* Sleeps while *addr == expected. deadline is absolute on `clock`, or NULL.
 * Returns 0 (woken, or the value differed) or ETIMEDOUT / EINVAL. */
int px_futex_wait(void *addr, unsigned expected, clockid_t clock, const struct timespec *deadline);
void px_futex_wake(void *addr, int count);
int px_thread_id(void);

#endif
