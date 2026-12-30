/* sem_destroy - POSIX.1-2024, <semaphore.h> */
#include "px_semaphore.h"
#include <semaphore.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include "../pthread/futex.h"

int px_sem_destroy(px_sem_t *s)
{
    (void)s;
    return 0;
}
