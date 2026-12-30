/* wait - POSIX.1-2024, <sys/wait.h> */
#include "px_wait.h"
#include <sys/wait.h>
#include <stddef.h>
#include <unistd.h>
#include <sys/syscall.h>

pid_t px_wait(int *status)
{
    return px_waitpid(-1, status, 0);
}
