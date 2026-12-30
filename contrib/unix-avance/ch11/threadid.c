/* Fig 11.2: process and thread IDs of a new thread */
#include "apue.h"
#include <pthread.h>
static void printids(const char *s)
{
    printf("%s pid %lu tid %lu\n", s, (unsigned long)getpid(), (unsigned long)pthread_self());
}
static void *thr_fn(void *arg) { printids("new thread: "); return NULL; }
int main(void)
{
    pthread_t tid;
    int e = pthread_create(&tid, NULL, thr_fn, NULL);
    if (e != 0)
        err_exit(e, "can't create thread");
    printids("main thread:");
    pthread_join(tid, NULL);
    return 0;
}
