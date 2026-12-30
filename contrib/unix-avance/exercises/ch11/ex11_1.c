/* Ex. 11.1: pass a structure between threads through storage the caller owns */
#include "apue.h"
#include <pthread.h>
struct foo { int a, b, c, d; };
static void *fn(void *arg)
{
    *(struct foo *)arg = (struct foo){ 1, 2, 3, 4 };
    return arg;
}
int main(void)
{
    struct foo mine;
    pthread_t t;
    void *ret;
    int e = pthread_create(&t, NULL, fn, &mine);
    if (e != 0 || (e = pthread_join(t, &ret)) != 0)
        err_exit(e, "thread");
    struct foo *p = ret;
    printf("foo = %d %d %d %d\n", p->a, p->b, p->c, p->d);
    return 0;
}
