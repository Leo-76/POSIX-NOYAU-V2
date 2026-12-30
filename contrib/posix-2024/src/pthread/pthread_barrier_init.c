/* pthread_barrier_init - POSIX.1-2024, <pthread.h> */
#include "px_pthread.h"
#include <pthread.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "futex.h"

int px_pthread_barrier_init(px_pthread_barrier_t *restrict b,
                            const px_pthread_barrierattr_t *restrict a, unsigned count)
{
    (void)a;
    if (count == 0)
        return EINVAL;
    memset(b, 0, sizeof *b);
    b->needed = count;
    return 0;
}
