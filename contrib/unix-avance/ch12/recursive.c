/* Fig 12.6-12.8: timeouts managed with a recursive mutex */
#include "apue.h"
#include <pthread.h>
static pthread_mutexattr_t attr;
static pthread_mutex_t mutex;
static pthread_barrier_t fired;
struct to_info { void (*fn)(void *); void *arg; struct timespec wait; };

static void *timeout_helper(void *arg)
{
    struct to_info *tip = arg;
    clock_nanosleep(CLOCK_MONOTONIC, 0, &tip->wait, NULL);
    tip->fn(tip->arg);
    free(tip);
    return NULL;
}
/* run func(arg) at "when"; if that is impossible or past, run it now */
static void timeout(const struct timespec *when, void (*func)(void *), void *arg)
{
    struct timespec now;
    clock_gettime(CLOCK_REALTIME, &now);
    if (when->tv_sec > now.tv_sec ||
        (when->tv_sec == now.tv_sec && when->tv_nsec > now.tv_nsec)) {
        struct to_info *tip = malloc(sizeof *tip);
        if (tip != NULL) {
            tip->fn = func;
            tip->arg = arg;
            tip->wait.tv_sec = when->tv_sec - now.tv_sec;
            tip->wait.tv_nsec = when->tv_nsec - now.tv_nsec;
            if (tip->wait.tv_nsec < 0) {
                tip->wait.tv_sec--;
                tip->wait.tv_nsec += 1000000000L;
            }
            pthread_t tid;
            if (pthread_create(&tid, NULL, timeout_helper, tip) == 0) {
                pthread_detach(tid);
                return;
            }
            free(tip);
        }
    }
    func(arg);
}
static void retry(void *arg)
{
    pthread_mutex_lock(&mutex);     /* may already be held by this thread */
    printf("retry(%ld)\n", (long)arg);
    pthread_mutex_unlock(&mutex);
    if (arg == (void *)1)
        pthread_barrier_wait(&fired);
}
int main(void)
{
    struct timespec when;
    pthread_mutexattr_init(&attr);
    pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);
    pthread_mutex_init(&mutex, &attr);
    pthread_barrier_init(&fired, NULL, 2);
    pthread_mutex_lock(&mutex);
    clock_gettime(CLOCK_REALTIME, &when);
    timeout(&when, retry, (void *)0);       /* immediate: recursion on mutex */
    when.tv_sec += 1;
    timeout(&when, retry, (void *)1);
    pthread_mutex_unlock(&mutex);
    pthread_barrier_wait(&fired);
    return 0;
}
