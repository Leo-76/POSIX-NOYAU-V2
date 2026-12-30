/* posix_spawnattr_setflags - POSIX.1-2024, <spawn.h> */
#include "px_spawn.h"
#include <errno.h>
#include <fcntl.h>
#include <spawn.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "action.h"

int px_posix_spawnattr_setflags(px_posix_spawnattr_t *a, short flags)
{
    short known = POSIX_SPAWN_RESETIDS | POSIX_SPAWN_SETPGROUP | POSIX_SPAWN_SETSIGDEF
                | POSIX_SPAWN_SETSIGMASK | POSIX_SPAWN_SETSCHEDPARAM | POSIX_SPAWN_SETSCHEDULER;

#ifdef POSIX_SPAWN_SETSID
    known |= POSIX_SPAWN_SETSID;
#endif
    if (flags & ~known)
        return EINVAL;
    a->flags = flags;
    return 0;
}
