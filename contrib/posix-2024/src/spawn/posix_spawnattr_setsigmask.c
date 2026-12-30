/* posix_spawnattr_setsigmask - POSIX.1-2024, <spawn.h> */
#include "px_spawn.h"
#include <errno.h>
#include <fcntl.h>
#include <spawn.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "action.h"

int px_posix_spawnattr_setsigmask(px_posix_spawnattr_t *a, const sigset_t *restrict v)
{
    a->sigmask = *v;
    return 0;
}
