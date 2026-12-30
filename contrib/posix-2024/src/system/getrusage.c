/* getrusage - POSIX.1-2024, <sys/...> */
#include "px_system.h"
#include <errno.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <sys/resource.h>

int px_getrusage(int who, struct rusage *usage)
{
    return (int)syscall(SYS_getrusage, who, usage);
}
