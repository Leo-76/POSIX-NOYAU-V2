/* shmget - POSIX.1-2024, <sys/ipc.h> */
#include "px_ipc.h"
#include <errno.h>
#include <stdarg.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/sem.h>
#include <sys/shm.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <unistd.h>

int px_shmget(key_t key, size_t size, int flags)
{
    return (int)syscall(SYS_shmget, key, size, flags);
}
