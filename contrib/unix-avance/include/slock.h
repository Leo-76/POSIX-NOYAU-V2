#ifndef SLOCK_H
#define SLOCK_H
#include <semaphore.h>
struct slock { sem_t *semp; char name[64]; };
struct slock *s_alloc(void);
void s_free(struct slock *sp);
int s_lock(struct slock *sp);
int s_trylock(struct slock *sp);
int s_unlock(struct slock *sp);
#endif
