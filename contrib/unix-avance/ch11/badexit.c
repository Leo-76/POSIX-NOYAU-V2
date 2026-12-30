/* Fig 11.4 corrected: never return the address of an automatic variable */
#include "apue.h"
#include <pthread.h>
struct foo { int a, b, c, d; };
static void *fn(void *arg)
{
    struct foo *fp = malloc(sizeof *fp);    /* outlives the thread */
    if (fp != NULL)
        *fp = (struct foo){ 1, 2, 3, 4 };
    return fp;
}
int main(void)
{
    pthread_t tid;
    void *ret;
    int e = pthread_create(&tid, NULL, fn, NULL);
    if (e != 0 || (e = pthread_join(tid, &ret)) != 0)
        err_exit(e, "thread error");
    struct foo *fp = ret;
    if (fp == NULL)
        err_quit("out of memory");
    printf("foo = %d %d %d %d\n", fp->a, fp->b, fp->c, fp->d);
    free(fp);
    return 0;
}
