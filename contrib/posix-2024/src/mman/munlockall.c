/* munlockall - POSIX.1-2024, <sys/mman.h> */
#include "px_mman.h"
#include <sys/mman.h>
#include <errno.h>
#include <unistd.h>
#include <sys/syscall.h>

int px_munlockall(void)
{
    return (int)syscall(SYS_munlockall);
}
