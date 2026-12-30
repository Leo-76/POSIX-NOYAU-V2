/* kill - POSIX.1-2024, <signal.h> */
#include "px_signal.h"
#include <signal.h>
#include <errno.h>
#include <stddef.h>
#include <unistd.h>
#include <sys/syscall.h>

int px_kill(pid_t pid, int sig)
{
    return (int)syscall(SYS_kill, pid, sig);
}
