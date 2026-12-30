/* Fig 11.5: thread cleanup handlers */
#include "apue.h"
#include <pthread.h>
static void cleanup(void *arg) { printf("cleanup: %s\n", (char *)arg); }
static void *fn(void *arg)
{
    printf("thread %ld start\n", (long)arg);
    pthread_cleanup_push(cleanup, "first handler");
    pthread_cleanup_push(cleanup, "second handler");
    if (arg == (void *)2)
        pthread_exit(arg);              /* runs both handlers */
    pthread_cleanup_pop(0);
    pthread_cleanup_pop(0);
    return arg;
}
int main(void)
{
    for (long i = 1; i <= 2; i++) {
        pthread_t tid;
        void *ret;
        int e = pthread_create(&tid, NULL, fn, (void *)i);
        if (e != 0 || (e = pthread_join(tid, &ret)) != 0)
            err_exit(e, "thread error");
        printf("thread %ld exit code %ld\n", i, (long)ret);
        fflush(stdout);
    }
    return 0;
}
