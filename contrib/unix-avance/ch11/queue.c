/* Fig 11.14: a job queue protected by a reader-writer lock */
#include "apue.h"
#include <pthread.h>
struct job { struct job *next, *prev; pthread_t id; int val; };
struct queue { struct job *head, *tail; pthread_rwlock_t lock; };

static void queue_insert(struct queue *q, struct job *j)    /* at the head */
{
    pthread_rwlock_wrlock(&q->lock);
    j->next = q->head;
    j->prev = NULL;
    if (q->head) q->head->prev = j; else q->tail = j;
    q->head = j;
    pthread_rwlock_unlock(&q->lock);
}
static void queue_append(struct queue *q, struct job *j)
{
    pthread_rwlock_wrlock(&q->lock);
    j->next = NULL;
    j->prev = q->tail;
    if (q->tail) q->tail->next = j; else q->head = j;
    q->tail = j;
    pthread_rwlock_unlock(&q->lock);
}
static void queue_remove(struct queue *q, struct job *j)
{
    pthread_rwlock_wrlock(&q->lock);
    if (j->prev) j->prev->next = j->next; else q->head = j->next;
    if (j->next) j->next->prev = j->prev; else q->tail = j->prev;
    pthread_rwlock_unlock(&q->lock);
}
static struct job *queue_find(struct queue *q, pthread_t id)
{
    struct job *j;
    pthread_rwlock_rdlock(&q->lock);
    for (j = q->head; j != NULL && !pthread_equal(j->id, id); j = j->next)
        ;
    pthread_rwlock_unlock(&q->lock);
    return j;
}
int main(void)
{
    static struct queue q = { .lock = PTHREAD_RWLOCK_INITIALIZER };
    static struct job a = { .val = 1 }, b = { .val = 2 }, c = { .val = 3 };
    a.id = b.id = c.id = pthread_self();
    queue_insert(&q, &a);
    queue_append(&q, &b);
    queue_insert(&q, &c);
    queue_remove(&q, &a);
    struct job *f = queue_find(&q, pthread_self());
    printf("first = %d, last = %d, found = %d\n", q.head->val, q.tail->val, f ? f->val : -1);
    return 0;
}
