/* sigqueue - POSIX.1-2024, <signal.h> */
#include "px_signal.h"
#include <signal.h>
#include <errno.h>
#include <stddef.h>
#include <unistd.h>
#include <sys/syscall.h>
#include <string.h>

int px_sigqueue(pid_t pid, int sig, union sigval value)
{
    siginfo_t info;

    memset(&info, 0, sizeof info);
    info.si_signo = sig;
    info.si_code = SI_QUEUE;
    info.si_pid = (pid_t)syscall(SYS_getpid);
    info.si_uid = (uid_t)syscall(SYS_getuid);
    info.si_value = value;
    return (int)syscall(SYS_rt_sigqueueinfo, pid, sig, &info);
}
