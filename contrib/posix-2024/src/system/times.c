/* times - POSIX.1-2024, <sys/...> */
#include "px_system.h"
#include <errno.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <sys/times.h>

clock_t px_times(struct tms *buf)
{
    return (clock_t)syscall(SYS_times, buf);
}
