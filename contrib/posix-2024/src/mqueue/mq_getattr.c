/* mq_getattr - POSIX.1-2024, <mqueue.h> */
#include "px_mqueue.h"
#include <errno.h>
#include <fcntl.h>
#include <mqueue.h>
#include <stdarg.h>
#include <sys/syscall.h>
#include <unistd.h>

int px_mq_getattr(mqd_t q, struct mq_attr *attr)
{
    return (int)syscall(SYS_mq_getsetattr, q, NULL, attr);
}
