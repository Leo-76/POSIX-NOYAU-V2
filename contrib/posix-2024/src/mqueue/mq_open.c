/* mq_open - POSIX.1-2024, <mqueue.h> */
#include "px_mqueue.h"
#include <errno.h>
#include <fcntl.h>
#include <mqueue.h>
#include <stdarg.h>
#include <sys/syscall.h>
#include <unistd.h>

/* Names have the form "/name"; the kernel wants them without the slash. */
mqd_t px_mq_open(const char *name, int oflag, ...)
{
    mode_t mode = 0;
    struct mq_attr *attr = NULL;

    if (name[0] != '/') {
        errno = EINVAL;
        return (mqd_t)-1;
    }
    if (oflag & O_CREAT) {
        va_list ap;

        va_start(ap, oflag);
        mode = va_arg(ap, mode_t);
        attr = va_arg(ap, struct mq_attr *);
        va_end(ap);
    }
    return (mqd_t)syscall(SYS_mq_open, name + 1, oflag, mode, attr);
}
