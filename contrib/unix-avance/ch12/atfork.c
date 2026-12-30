/* Fig 12.17: keep locks consistent across fork with pthread_atfork */
#include "apue.h"
#include <pthread.h>
static pthread_mutex_t lock1 = PTHREAD_MUTEX_INITIALIZER, lock2 = PTHREAD_MUTEX_INITIALIZER;
static void prepare(void)
{
    puts("preparing locks...");
    pthread_mutex_lock(&lock1);
    pthread_mutex_lock(&lock2);
}
static void unlock_both(const char *who)
{
    printf("%s unlocking locks...\n", who);
    pthread_mutex_unlock(&lock1);
    pthread_mutex_unlock(&lock2);
}
static void parent(void) { unlock_both("parent"); }
static void child(void) { unlock_both("child"); }
static void *fn(void *arg) { puts("thread started..."); pause(); return NULL; }
int main(void)
{
    pthread_t tid;
    int e;
    if ((e = pthread_atfork(prepare, parent, child)) != 0 ||
        (e = pthread_create(&tid, NULL, fn, NULL)) != 0)
        err_exit(e, "setup error");
    sleep_us(100000);
    puts("parent about to fork...");
    fflush(stdout);
    pid_t pid = fork();
    if (pid < 0)
        err_sys("fork failed");
    if (pid == 0) {
        puts("child returned from fork");
    } else {
        waitpid(pid, NULL, 0);
        puts("parent returned from fork");
    }
    return 0;
}
