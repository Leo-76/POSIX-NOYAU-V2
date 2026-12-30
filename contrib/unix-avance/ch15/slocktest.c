/* Fig 15.35: use the semaphore based lock from several threads */
#include "apue.h"
#include <pthread.h>
#include "slock.h"
static struct slock *l;
static long n;
static void *fn(void *arg)
{
    for (int i = 0; i < 20000; i++) {
        s_lock(l);
        n++;
        s_unlock(l);
    }
    return NULL;
}
int main(void)
{
    pthread_t t[4];
    if ((l = s_alloc()) == NULL)
        err_sys("s_alloc");
    for (int i = 0; i < 4; i++)
        pthread_create(&t[i], NULL, fn, NULL);
    for (int i = 0; i < 4; i++)
        pthread_join(t[i], NULL);
    printf("counter = %ld\n", n);
    s_free(l);
    return 0;
}
