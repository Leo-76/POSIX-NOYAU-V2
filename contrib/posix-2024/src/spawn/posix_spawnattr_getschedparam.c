/* posix_spawnattr_getschedparam - POSIX.1-2024, <spawn.h> */
#include "px_spawn.h"
#include <errno.h>
#include <fcntl.h>
#include <spawn.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "action.h"

int px_posix_spawnattr_getschedparam(const px_posix_spawnattr_t *restrict a, struct sched_param *restrict out)
{
    *out = a->schedparam;
    return 0;
}
