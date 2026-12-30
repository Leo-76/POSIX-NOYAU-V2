/* open - POSIX.1-2024, <fcntl.h> */
#include "px_fcntl.h"
#include <fcntl.h>
#include <stdarg.h>

int px_open(const char *path, int flags, ...)
{
    mode_t mode = 0;

    if ((flags & O_CREAT) || (flags & O_TMPFILE) == O_TMPFILE) {
        va_list ap;

        va_start(ap, flags);
        mode = va_arg(ap, mode_t);
        va_end(ap);
    }
    return px_openat(AT_FDCWD, path, flags, mode);
}
