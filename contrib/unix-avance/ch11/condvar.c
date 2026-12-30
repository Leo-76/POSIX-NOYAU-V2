/* Fig 11.15: a message queue with a condition variable */
#include "apue.h"
#include <pthread.h>
struct msg { struct msg *next; int val; };
static struct msg *workq;
static pthread_cond_t qready = PTHREAD_COND_INITIALIZER;
static pthread_mutex_t qlock = PTHREAD_MUTEX_INITIALIZER;

static void enqueue(struct msg *mp)
{
    pthread_mutex_lock(&qlock);
    mp->next = workq;
    workq = mp;
    pthread_mutex_unlock(&qlock);
    pthread_cond_signal(&qready);
}
static void *consumer(void *arg)
{
    long sum = 0;
    for (int done = 0; !done; ) {
        pthread_mutex_lock(&qlock);
        while (workq == NULL)
            pthread_cond_wait(&qready, &qlock);
        struct msg *mp = workq;
        workq = mp->next;
        pthread_mutex_unlock(&qlock);
        if (mp->val < 0) done = 1; else sum += mp->val;
        free(mp);
    }
    return (void *)sum;
}
static void post(int v)
{
    struct msg *m = malloc(sizeof *m);
    if (m == NULL)
        err_sys("malloc");
    m->val = v;
    enqueue(m);
}
int main(void)
{
    pthread_t t[3];
    long total = 0;
    for (int i = 0; i < 3; i++)
        pthread_create(&t[i], NULL, consumer, NULL);
    for (int i = 1; i <= 1000; i++)
        post(i);
    /* the list is a stack: wait until it drains before sending the stop marks */
    for (int empty = 0; !empty; ) {
        pthread_mutex_lock(&qlock);
        empty = workq == NULL;
        pthread_mutex_unlock(&qlock);
        if (!empty) sleep_us(100);
    }
    for (int i = 0; i < 3; i++)
        post(-1);
    for (int i = 0; i < 3; i++) {
        void *r;
        pthread_join(t[i], &r);
        total += (long)r;
    }
    printf("total = %ld\n", total);
    return 0;
}
