/* getresgid - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <sys/syscall.h>
#include <unistd.h>

int px_getresgid(gid_t *r, gid_t *e, gid_t *s)
{
    return syscall(SYS_getresgid, r, e, s);
}
