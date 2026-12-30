/* abort - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include <pthread.h>
#include <signal.h>
#include <unistd.h>

_Noreturn void px_abort(void)
{
    sigset_t set;

    sigemptyset(&set);
    sigaddset(&set, SIGABRT);
    pthread_sigmask(SIG_UNBLOCK, &set, NULL);
    raise(SIGABRT);              /* lets a handler run */
    signal(SIGABRT, SIG_DFL);
    raise(SIGABRT);
    _exit(127);
}
