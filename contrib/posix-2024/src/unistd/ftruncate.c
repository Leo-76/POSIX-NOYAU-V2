/* ftruncate - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <sys/syscall.h>
#include <unistd.h>

int px_ftruncate(int fd, off_t len)
{
    return syscall(SYS_ftruncate, fd, len);
}
