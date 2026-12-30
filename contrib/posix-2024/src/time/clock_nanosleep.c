/* clock_nanosleep - POSIX.1-2024, <time.h> */
#include "px_time.h"
#include <errno.h>
#include <sys/syscall.h>
#include <unistd.h>

/* Returns the error number and leaves errno unchanged. */
int px_clock_nanosleep(clockid_t id, int flags, const struct timespec *req, struct timespec *rem)
{
    int saved = errno, err;

    err = syscall(SYS_clock_nanosleep, id, flags, req, rem) == 0 ? 0 : errno;
    errno = saved;
    return err;
}
