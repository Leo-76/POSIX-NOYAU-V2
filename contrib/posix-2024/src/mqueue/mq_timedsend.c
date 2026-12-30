/* mq_timedsend - POSIX.1-2024, <mqueue.h> */
#include "px_mqueue.h"
#include <errno.h>
#include <fcntl.h>
#include <mqueue.h>
#include <stdarg.h>
#include <sys/syscall.h>
#include <unistd.h>

int px_mq_timedsend(mqd_t q, const char *msg, size_t len, unsigned priority, const struct timespec *deadline)
{
    return (int)syscall(SYS_mq_timedsend, q, msg, len, priority, deadline);
}
