/* Fig 12.16: one thread handles all signals synchronously */
#include "apue.h"
#include <pthread.h>
static int quitflag;
static sigset_t mask;
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t waitloc = PTHREAD_COND_INITIALIZER;
static void *thr_fn(void *arg)
{
    for (;;) {
        int signo, e = sigwait(&mask, &signo);
        if (e != 0)
            err_exit(e, "sigwait failed");
        switch (signo) {
        case SIGINT:
            printf("\ninterrupt\n");
            fflush(stdout);
            break;
        case SIGQUIT:
            pthread_mutex_lock(&lock);
            quitflag = 1;
            pthread_mutex_unlock(&lock);
            pthread_cond_signal(&waitloc);
            return NULL;
        default:
            err_quit("unexpected signal %d", signo);
        }
    }
}
int main(void)
{
    sigset_t oldmask;
    pthread_t tid;
    int e;
    sigemptyset(&mask);
    sigaddset(&mask, SIGINT);
    sigaddset(&mask, SIGQUIT);
    if ((e = pthread_sigmask(SIG_BLOCK, &mask, &oldmask)) != 0)
        err_exit(e, "SIG_BLOCK error");
    if ((e = pthread_create(&tid, NULL, thr_fn, NULL)) != 0)
        err_exit(e, "can't create thread");
    pthread_mutex_lock(&lock);
    while (quitflag == 0)
        pthread_cond_wait(&waitloc, &lock);
    pthread_mutex_unlock(&lock);
    pthread_join(tid, NULL);
    pthread_sigmask(SIG_SETMASK, &oldmask, NULL);
    return 0;
}
