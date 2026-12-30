/* _exit - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <sys/syscall.h>
#include <unistd.h>

_Noreturn void px__exit(int status)
{
    for (;;)
        syscall(SYS_exit_group, status);
}
