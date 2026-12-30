/* sem_close - POSIX.1-2024, <semaphore.h> */
#include "px_semaphore.h"
#include <semaphore.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdlib.h>
#include <sys/mman.h>
#include "../pthread/futex.h"
#include "named.h"

int px_sem_close(px_sem_t *s)
{
    pthread_mutex_lock(&px_named_lock);
    for (struct px_named **at = &px_named_list; *at != NULL; at = &(*at)->next)
        if ((*at)->sem == s) {
            struct px_named *n = *at;

            if (--n->uses == 0) {
                *at = n->next;
                munmap(s, sizeof *s);
                free(n);
            }
            pthread_mutex_unlock(&px_named_lock);
            return 0;
        }
    pthread_mutex_unlock(&px_named_lock);
    errno = EINVAL;
    return -1;
}
