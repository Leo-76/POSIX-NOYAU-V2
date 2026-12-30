/* Fig 11.10-11.12: reference counted objects in a hash table with one mutex */
#include "apue.h"
#include <pthread.h>
#define NHASH 29
struct foo { int count, id; pthread_mutex_t lock; struct foo *next; };
static struct foo *fh[NHASH];
static pthread_mutex_t hashlock = PTHREAD_MUTEX_INITIALIZER;   /* guards fh and count */

static struct foo *foo_alloc(int id)
{
    struct foo *fp = calloc(1, sizeof *fp);
    if (fp == NULL || pthread_mutex_init(&fp->lock, NULL) != 0) {
        free(fp);
        return NULL;
    }
    fp->count = 1;
    fp->id = id;
    pthread_mutex_lock(&hashlock);
    fp->next = fh[(unsigned)id % NHASH];
    fh[(unsigned)id % NHASH] = fp;
    pthread_mutex_unlock(&hashlock);
    return fp;
}
static struct foo *foo_find(int id)
{
    struct foo *fp;
    pthread_mutex_lock(&hashlock);
    for (fp = fh[(unsigned)id % NHASH]; fp != NULL; fp = fp->next)
        if (fp->id == id) {
            fp->count++;
            break;
        }
    pthread_mutex_unlock(&hashlock);
    return fp;
}
static void foo_rele(struct foo *fp)
{
    pthread_mutex_lock(&hashlock);
    if (--fp->count > 0) {
        pthread_mutex_unlock(&hashlock);
        return;
    }
    struct foo **pp = &fh[(unsigned)fp->id % NHASH];
    while (*pp != fp)
        pp = &(*pp)->next;
    *pp = fp->next;
    pthread_mutex_unlock(&hashlock);
    pthread_mutex_destroy(&fp->lock);
    free(fp);
}
static void *worker(void *arg)
{
    for (int i = 0; i < 20000; i++) {
        struct foo *fp = foo_find(7);
        if (fp == NULL)
            err_quit("object vanished");
        foo_rele(fp);
    }
    return NULL;
}
int main(void)
{
    struct foo *fp = foo_alloc(7);
    pthread_t t[4];
    if (fp == NULL)
        err_quit("alloc failed");
    for (int i = 0; i < 4; i++)
        pthread_create(&t[i], NULL, worker, NULL);
    for (int i = 0; i < 4; i++)
        pthread_join(t[i], NULL);
    printf("count = %d\n", fp->count);
    foo_rele(fp);
    printf("still there: %s\n", foo_find(7) ? "yes" : "no");
    return 0;
}
