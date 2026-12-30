/* mq_notify - POSIX.1-2024, <mqueue.h> */
#include "px_mqueue.h"
#include <errno.h>
#include <fcntl.h>
#include <mqueue.h>
#include <stdarg.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <signal.h>

/* SIGEV_THREAD is not supported. */
int px_mq_notify(mqd_t q, const struct sigevent *event)
{
    if (event != NULL && event->sigev_notify == SIGEV_THREAD) {
        errno = ENOSYS;
        return -1;
    }
    return (int)syscall(SYS_mq_notify, q, event);
}
