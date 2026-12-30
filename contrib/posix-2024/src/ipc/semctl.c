/* semctl - POSIX.1-2024, <sys/ipc.h> */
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

/* The optional fourth argument is the caller's union semun. */
int px_semctl(int id, int num, int cmd, ...)
{
    unsigned long arg = 0;
    va_list ap;

    switch (cmd) {
    case SETVAL:
    case GETALL:
    case SETALL:
    case IPC_STAT:
    case IPC_SET:
        va_start(ap, cmd);
        arg = va_arg(ap, unsigned long);
        va_end(ap);
        break;
    }
    return (int)syscall(SYS_semctl, id, num, cmd, arg);
}
