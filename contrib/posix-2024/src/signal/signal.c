/* signal - POSIX.1-2024, <signal.h> */
#include "px_signal.h"
#include <signal.h>
#include <errno.h>
#include <stddef.h>
#include <unistd.h>
#include <sys/syscall.h>

void (*px_signal(int sig, void (*handler)(int)))(int)
{
    struct sigaction act = {0}, old;

    act.sa_handler = handler;
    act.sa_flags = SA_RESTART;
    return px_sigaction(sig, &act, &old) == 0 ? old.sa_handler : SIG_ERR;
}
