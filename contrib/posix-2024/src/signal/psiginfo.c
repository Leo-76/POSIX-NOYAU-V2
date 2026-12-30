/* psiginfo - POSIX.1-2024, <signal.h> */
#include "px_signal.h"
#include <signal.h>
#include <errno.h>
#include <stddef.h>
#include <unistd.h>
#include <sys/syscall.h>

void px_psiginfo(const siginfo_t *info, const char *message)
{
    px_psignal(info->si_signo, message);
}
