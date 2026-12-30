/* uname - POSIX.1-2024, <sys/...> */
#include "px_system.h"
#include <errno.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <sys/utsname.h>

int px_uname(struct utsname *name)
{
    return (int)syscall(SYS_uname, name);
}
