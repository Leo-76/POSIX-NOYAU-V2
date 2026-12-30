/* mq_receive - POSIX.1-2024, <mqueue.h> */
#include "px_mqueue.h"
#include <errno.h>
#include <fcntl.h>
#include <mqueue.h>
#include <stdarg.h>
#include <sys/syscall.h>
#include <unistd.h>

ssize_t px_mq_receive(mqd_t q, char *msg, size_t len, unsigned *priority)
{
    return px_mq_timedreceive(q, msg, len, priority, NULL);
}
