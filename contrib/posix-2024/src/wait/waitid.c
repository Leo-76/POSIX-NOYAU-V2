/* waitid - POSIX.1-2024, <sys/wait.h> */
#include "px_wait.h"
#include <sys/wait.h>
#include <stddef.h>
#include <unistd.h>
#include <sys/syscall.h>

int px_waitid(idtype_t type, id_t id, siginfo_t *info, int options)
{
    return (int)syscall(SYS_waitid, type, id, info, options, NULL);
}
