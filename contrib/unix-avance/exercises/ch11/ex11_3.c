/* Ex. 11.2 and 11.3: workers that sleep on a condition variable for their jobs */
#include "apue.h"
/*
 * Difficulties met: a job is for one given thread, so a signal may wake the
 * wrong one (hence broadcast); a condition variable needs a mutex, so the
 * reader-writer lock is replaced by a mutex; workers need a way to stop.
 */
#include <pthread.h>
struct job { struct job *next; pthread_t owner; int val, stop; };
static struct { struct job *head; pthread_mutex_t lock; pthread_cond_t ready; } q =
    { NULL, PTHREAD_MUTEX_INITIALIZER, PTHREAD_COND_INITIALIZER };

static void job_append(pthread_t owner, int val, int stop)
{
    struct job *j = malloc(sizeof *j), **pp;
    if (j == NULL) err_sys("malloc");
    *j = (struct job){ NULL, owner, val, stop };
    pthread_mutex_lock(&q.lock);
    for (pp = &q.head; *pp != NULL; pp = &(*pp)->next)
        ;
    *pp = j;
    pthread_cond_broadcast(&q.ready);
    pthread_mutex_unlock(&q.lock);
}
static void *worker(void *arg)
{
    long sum = 0;
    for (;;) {
        struct job **pp, *j;
        pthread_mutex_lock(&q.lock);
        for (;;) {
            for (pp = &q.head; *pp != NULL && !pthread_equal((*pp)->owner, pthread_self()); )
                pp = &(*pp)->next;
            if (*pp != NULL) break;
            pthread_cond_wait(&q.ready, &q.lock);
        }
        j = *pp;
        *pp = j->next;
        pthread_mutex_unlock(&q.lock);
        int stop = j->stop;
        sum += j->val;
        free(j);
        if (stop) return (void *)sum;
    }
}
int main(void)
{
    pthread_t t[4];
    for (int i = 0; i < 4; i++)
        pthread_create(&t[i], NULL, worker, NULL);
    for (int v = 1; v <= 400; v++)
        job_append(t[v % 4], v, 0);
    long total = 0;
    for (int i = 0; i < 4; i++)
        job_append(t[i], 0, 1);
    for (int i = 0; i < 4; i++) {
        void *r;
        pthread_join(t[i], &r);
        total += (long)r;
    }
    printf("total = %ld\n", total);
    return 0;
}
