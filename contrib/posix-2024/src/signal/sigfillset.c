/* sigfillset - POSIX.1-2024, <signal.h> */
#include "px_signal.h"
#include <signal.h>
#include <errno.h>
#include <stddef.h>
#include <unistd.h>
#include <sys/syscall.h>
#include <string.h>

int px_sigfillset(sigset_t *set)
{
    memset(set, 0xff, sizeof *set);
    return 0;
}
