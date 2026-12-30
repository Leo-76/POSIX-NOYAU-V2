/* mq_send - POSIX.1-2024, <mqueue.h> */
#include "px_mqueue.h"
#include <errno.h>
#include <fcntl.h>
#include <mqueue.h>
#include <stdarg.h>
#include <sys/syscall.h>
#include <unistd.h>

int px_mq_send(mqd_t q, const char *msg, size_t len, unsigned priority)
{
    return px_mq_timedsend(q, msg, len, priority, NULL);
}
