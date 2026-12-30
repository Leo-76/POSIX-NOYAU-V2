/* Fig 11.3: fetch the exit status of threads */
#include "apue.h"
#include <pthread.h>
static void *fn1(void *arg) { printf("thread 1 returning\n"); return (void *)1; }
static void *fn2(void *arg) { printf("thread 2 exiting\n"); pthread_exit((void *)2); }
int main(void)
{
    pthread_t t[2];
    void *(*fn[])(void *) = { fn1, fn2 };
    for (int i = 0; i < 2; i++) {
        int e = pthread_create(&t[i], NULL, fn[i], NULL);
        if (e != 0)
            err_exit(e, "can't create thread %d", i + 1);
    }
    for (int i = 0; i < 2; i++) {
        void *ret;
        int e = pthread_join(t[i], &ret);
        if (e != 0)
            err_exit(e, "can't join");
        printf("thread %d exit code %ld\n", i + 1, (long)ret);
    }
    return 0;
}
