/* posix_spawnattr_setpgroup - POSIX.1-2024, <spawn.h> */
#include "px_spawn.h"
#include <errno.h>
#include <fcntl.h>
#include <spawn.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "action.h"

int px_posix_spawnattr_setpgroup(px_posix_spawnattr_t *a, pid_t v)
{
    a->pgroup = v;
    return 0;
}
