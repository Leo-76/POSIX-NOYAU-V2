/* fdopen - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include "internal.h"

px_FILE *px_fdopen(int fd, const char *mode)
{
    unsigned flags;
    int oflags, have;
    px_FILE *f;

    if (px_io_mode(mode, &flags, &oflags) != 0)
        return NULL;
    have = fcntl(fd, F_GETFL);
    if (have < 0)
        return NULL;
    if (((flags & PX_F_READ) && (have & O_ACCMODE) == O_WRONLY)
        || ((flags & PX_F_WRITE) && (have & O_ACCMODE) == O_RDONLY)) {
        errno = EINVAL;
        return NULL;
    }
    f = px_io_new();
    if (f == NULL)
        return NULL;
    if ((flags & PX_F_APPEND) && !(have & O_APPEND))
        fcntl(fd, F_SETFL, have | O_APPEND);
    if (oflags & O_CLOEXEC)
        fcntl(fd, F_SETFD, FD_CLOEXEC);
    f->flags = flags;
    px_io_use_fd(f, fd);
    px_io_link(f);
    return f;
}
