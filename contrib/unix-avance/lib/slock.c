/* Mutual exclusion built on a POSIX named semaphore (Figure 15.35). */
#include "apue.h"
#include "slock.h"
#include <stdatomic.h>

struct slock *s_alloc(void)
{
    static atomic_int cnt;
    struct slock *sp = malloc(sizeof *sp);
    if (sp == NULL)
        return NULL;
    do {
        snprintf(sp->name, sizeof sp->name, "/apue.%ld.%d", (long)getpid(),
                 atomic_fetch_add(&cnt, 1));
        sp->semp = sem_open(sp->name, O_CREAT | O_EXCL, S_IRWXU, 1);
    } while (sp->semp == SEM_FAILED && errno == EEXIST);
    if (sp->semp == SEM_FAILED) {
        free(sp);
        return NULL;
    }
    sem_unlink(sp->name);       /* lives as long as it stays open */
    return sp;
}
void s_free(struct slock *sp) { sem_close(sp->semp); free(sp); }
int s_lock(struct slock *sp) { return sem_wait(sp->semp); }
int s_trylock(struct slock *sp) { return sem_trywait(sp->semp); }
int s_unlock(struct slock *sp) { return sem_post(sp->semp); }
