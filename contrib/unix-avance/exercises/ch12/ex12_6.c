/* Ex. 12.6: a thread-safe sleep without nanosleep (select with a timeout) */
#include "apue.h"
/* SIGALRM and alarm() are process wide, so they are not used at all. */
#include <pthread.h>
#include <sys/select.h>
static unsigned int ts_sleep(unsigned int seconds)
{
    struct timeval tv = { seconds, 0 };
    if (select(0, NULL, NULL, NULL, &tv) == 0)
        return 0;
    return (unsigned)(tv.tv_sec + (tv.tv_usec > 0));    /* Linux: time left */
}
static void *fn(void *arg) { return (void *)(long)ts_sleep(1); }
int main(void)
{
    pthread_t t[4];
    time_t start = time(NULL);
    for (int i = 0; i < 4; i++)
        pthread_create(&t[i], NULL, fn, NULL);
    for (int i = 0; i < 4; i++)
        pthread_join(t[i], NULL);
    printf("four threads slept together in %s\n", time(NULL) - start <= 2 ? "about 1 s" : "too long");
    return 0;
}
