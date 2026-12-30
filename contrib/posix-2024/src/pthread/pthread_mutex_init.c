/* pthread_mutex_init - POSIX.1-2024, <pthread.h> */
#include "px_pthread.h"
#include <pthread.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "futex.h"

int px_pthread_mutex_init(px_pthread_mutex_t *restrict m, const px_pthread_mutexattr_t *restrict a)
{
    memset(m, 0, sizeof *m);
    if (a != NULL) {
        m->type = a->type;
        m->pshared = a->pshared;
        m->ceiling = a->ceiling;
    }
    return 0;
}
