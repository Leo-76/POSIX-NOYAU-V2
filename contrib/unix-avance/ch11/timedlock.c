/* Fig 11.13: pthread_mutex_timedlock on a mutex already held */
#include "apue.h"
#include <pthread.h>
static void show(const char *what)
{
    struct timespec t;
    char buf[64];
    clock_gettime(CLOCK_REALTIME, &t);
    strftime(buf, sizeof buf, "%r", localtime(&t.tv_sec));
    printf("%s %s\n", what, buf);
}
int main(void)
{
    pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
    struct timespec until;
    pthread_mutex_lock(&lock);
    show("mutex is locked at");
    clock_gettime(CLOCK_REALTIME, &until);
    until.tv_sec += 1;
    int e = pthread_mutex_timedlock(&lock, &until);
    show("the time is now");
    printf("timedlock: %s\n", e == 0 ? "locked again!" : strerror(e));
    return 0;
}
