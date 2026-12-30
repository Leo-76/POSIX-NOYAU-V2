/* sem_getvalue - POSIX.1-2024, <semaphore.h> */
#include "px_semaphore.h"
#include <semaphore.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include "../pthread/futex.h"

int px_sem_getvalue(px_sem_t *restrict s, int *restrict value)
{
    *value = (int)atomic_load(&s->value);
    return 0;
}
