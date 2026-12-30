/* posix_spawnattr_setschedparam - POSIX.1-2024, <spawn.h> */
#include "px_spawn.h"
#include <errno.h>
#include <fcntl.h>
#include <spawn.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "action.h"

int px_posix_spawnattr_setschedparam(px_posix_spawnattr_t *a, const struct sched_param *restrict v)
{
    a->schedparam = *v;
    return 0;
}
