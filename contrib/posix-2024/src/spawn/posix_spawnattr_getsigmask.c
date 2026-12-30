/* posix_spawnattr_getsigmask - POSIX.1-2024, <spawn.h> */
#include "px_spawn.h"
#include <errno.h>
#include <fcntl.h>
#include <spawn.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "action.h"

int px_posix_spawnattr_getsigmask(const px_posix_spawnattr_t *restrict a, sigset_t *restrict out)
{
    *out = a->sigmask;
    return 0;
}
