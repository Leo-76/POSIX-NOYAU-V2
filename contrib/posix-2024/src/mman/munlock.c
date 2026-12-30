/* munlock - POSIX.1-2024, <sys/mman.h> */
#include "px_mman.h"
#include <sys/mman.h>
#include <errno.h>
#include <unistd.h>
#include <sys/syscall.h>

int px_munlock(const void *addr, size_t len)
{
    return (int)syscall(SYS_munlock, addr, len);
}
