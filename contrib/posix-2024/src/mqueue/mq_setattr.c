/* mq_setattr - POSIX.1-2024, <mqueue.h> */
#include "px_mqueue.h"
#include <errno.h>
#include <fcntl.h>
#include <mqueue.h>
#include <stdarg.h>
#include <sys/syscall.h>
#include <unistd.h>

int px_mq_setattr(mqd_t q, const struct mq_attr *restrict attr, struct mq_attr *restrict old)
{
    return (int)syscall(SYS_mq_getsetattr, q, attr, old);
}
