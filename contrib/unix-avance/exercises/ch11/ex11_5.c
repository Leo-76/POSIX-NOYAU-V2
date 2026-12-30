/* Ex. 11.5: a barrier from a mutex and a condition variable */
#include "apue.h"
#include <pthread.h>
struct barrier { pthread_mutex_t m; pthread_cond_t c; unsigned need, here, round; };

/* returns 1 in exactly one thread of each round */
static int barrier_wait(struct barrier *b)
{
    int serial = 0;
    pthread_mutex_lock(&b->m);
    unsigned round = b->round;
    if (++b->here == b->need) {
        b->here = 0;
        b->round++;                 /* protects against reuse and spurious wakeups */
        serial = 1;
        pthread_cond_broadcast(&b->c);
    } else {
        while (round == b->round)
            pthread_cond_wait(&b->c, &b->m);
    }
    pthread_mutex_unlock(&b->m);
    return serial;
}
static struct barrier bar = { PTHREAD_MUTEX_INITIALIZER, PTHREAD_COND_INITIALIZER, 4, 0, 0 };
static int count[100];
static pthread_mutex_t cm = PTHREAD_MUTEX_INITIALIZER;
static void *fn(void *arg)
{
    long serials = 0;
    for (int r = 0; r < 100; r++) {
        pthread_mutex_lock(&cm);
        count[r]++;
        pthread_mutex_unlock(&cm);
        serials += barrier_wait(&bar);
        if (count[r] != 4) err_quit("passed the barrier too early");
    }
    return (void *)serials;
}
int main(void)
{
    pthread_t t[4];
    long total = 0;
    for (int i = 0; i < 4; i++)
        pthread_create(&t[i], NULL, fn, NULL);
    for (int i = 0; i < 4; i++) {
        void *r;
        pthread_join(t[i], &r);
        total += (long)r;
    }
    printf("100 rounds, %ld serial returns\n", total);
    return 0;
}
