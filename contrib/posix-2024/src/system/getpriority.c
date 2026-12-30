/* getpriority - POSIX.1-2024, <sys/...> */
#include "px_system.h"
#include <errno.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <sys/resource.h>

int px_getpriority(int which, id_t who)
{
    long r = syscall(SYS_getpriority, which, who);

    return r < 0 ? -1 : 20 - (int)r;        /* the kernel returns 20 - nice */
}
