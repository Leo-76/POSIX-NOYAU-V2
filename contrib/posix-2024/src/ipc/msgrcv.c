/* msgrcv - POSIX.1-2024, <sys/ipc.h> */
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

ssize_t px_msgrcv(int id, void *msg, size_t size, long type, int flags)
{
    return (ssize_t)syscall(SYS_msgrcv, id, msg, size, type, flags);
}
