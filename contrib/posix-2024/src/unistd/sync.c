/* sync - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <sys/syscall.h>
#include <unistd.h>

void px_sync(void)
{
    syscall(SYS_sync);
}
