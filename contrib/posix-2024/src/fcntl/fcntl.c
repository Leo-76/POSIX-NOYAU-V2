/* fcntl - POSIX.1-2024, <fcntl.h> */
#include "px_fcntl.h"
#include <fcntl.h>
#include <stdarg.h>
#include <sys/syscall.h>
#include <unistd.h>

/* The optional argument is an int or a pointer; a long holds either. */
int px_fcntl(int fd, int cmd, ...)
{
    va_list ap;
    long arg;

    va_start(ap, cmd);
    arg = va_arg(ap, long);
    va_end(ap);
    if (cmd == F_GETOWN) {
        struct f_owner_ex owner;

        if (syscall(SYS_fcntl, fd, F_GETOWN_EX, &owner) != 0)
            return -1;
        return owner.type == F_OWNER_PGRP ? -owner.pid : owner.pid;
    }
    return (int)syscall(SYS_fcntl, fd, cmd, arg);
}
