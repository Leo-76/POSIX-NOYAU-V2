/* getresuid - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <sys/syscall.h>
#include <unistd.h>

int px_getresuid(uid_t *r, uid_t *e, uid_t *s)
{
    return syscall(SYS_getresuid, r, e, s);
}
