/* Fig 12.4: create a thread in the detached state */
#include "apue.h"
#include <pthread.h>
static pthread_barrier_t done;
static void *fn(void *arg)
{
    puts("detached thread ran");
    pthread_barrier_wait(&done);
    return NULL;
}
static int makethread(void *(*f)(void *), void *arg)
{
    pthread_attr_t attr;
    pthread_t tid;
    int e = pthread_attr_init(&attr);
    if (e != 0)
        return e;
    e = pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
    if (e == 0)
        e = pthread_create(&tid, &attr, f, arg);
    pthread_attr_destroy(&attr);
    return e;
}
int main(void)
{
    pthread_barrier_init(&done, NULL, 2);
    int e = makethread(fn, NULL);
    if (e != 0)
        err_exit(e, "can't create thread");
    pthread_barrier_wait(&done);
    return 0;
}
