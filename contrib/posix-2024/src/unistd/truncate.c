/* truncate - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <sys/syscall.h>
#include <unistd.h>

int px_truncate(const char *path, off_t len)
{
    return syscall(SYS_truncate, path, len);
}
