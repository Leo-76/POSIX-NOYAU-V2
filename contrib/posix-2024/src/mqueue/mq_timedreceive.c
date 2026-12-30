/* mq_timedreceive - POSIX.1-2024, <mqueue.h> */
#include "px_mqueue.h"
#include <errno.h>
#include <fcntl.h>
#include <mqueue.h>
#include <stdarg.h>
#include <sys/syscall.h>
#include <unistd.h>

ssize_t px_mq_timedreceive(mqd_t q, char *restrict msg, size_t len, unsigned *restrict priority,
                           const struct timespec *restrict deadline)
{
    return (ssize_t)syscall(SYS_mq_timedreceive, q, msg, len, priority, deadline);
}
