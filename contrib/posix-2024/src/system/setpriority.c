/* setpriority - POSIX.1-2024, <sys/...> */
#include "px_system.h"
#include <errno.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <sys/resource.h>

int px_setpriority(int which, id_t who, int value)
{
    return (int)syscall(SYS_setpriority, which, who, value);
}
