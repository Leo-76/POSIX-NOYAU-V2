/* sigaltstack - POSIX.1-2024, <signal.h> */
#include "px_signal.h"
#include <signal.h>
#include <errno.h>
#include <stddef.h>
#include <unistd.h>
#include <sys/syscall.h>

int px_sigaltstack(const stack_t *restrict stack, stack_t *restrict old)
{
    return (int)syscall(SYS_sigaltstack, stack, old);
}
