/* Fig 13.7: a daemon thread that rereads its configuration on SIGHUP */
#include "apue.h"
/* reread [-d] : -d stays in the foreground and logs to standard error */
#include <pthread.h>
#include <syslog.h>
static sigset_t mask;
static void reread(void) { log_msg("rereading configuration"); }
static void *thr_fn(void *arg)
{
    for (;;) {
        int signo, e = sigwait(&mask, &signo);
        if (e != 0)
            log_exit(e, "sigwait failed");
        if (signo == SIGHUP) {
            reread();
        } else if (signo == SIGTERM) {
            log_msg("got SIGTERM; exiting");
            exit(0);
        }
    }
    return NULL;
}
int main(int argc, char *argv[])
{
    pthread_t tid;
    int e;
    log_to_stderr = argc > 1 && strcmp(argv[1], "-d") == 0;
    if (!log_to_stderr)
        daemonize("reread");
    log_open("reread", LOG_PID, LOG_DAEMON);
    sigemptyset(&mask);
    sigaddset(&mask, SIGHUP);
    sigaddset(&mask, SIGTERM);
    if ((e = pthread_sigmask(SIG_BLOCK, &mask, NULL)) != 0)
        log_exit(e, "SIG_BLOCK error");
    if ((e = pthread_create(&tid, NULL, thr_fn, NULL)) != 0)
        log_exit(e, "can't create thread");
    log_msg("ready");
    pthread_join(tid, NULL);
    return 0;
}
