/* waitpid - POSIX.1-2024, <sys/wait.h> */
#include "px_wait.h"
#include <sys/wait.h>
#include <stddef.h>
#include <unistd.h>
#include <sys/syscall.h>

pid_t px_waitpid(pid_t pid, int *status, int options)
{
    return (pid_t)syscall(SYS_wait4, pid, status, options, NULL);
}
