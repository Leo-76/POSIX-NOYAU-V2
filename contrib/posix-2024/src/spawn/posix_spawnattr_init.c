/* posix_spawnattr_init - POSIX.1-2024, <spawn.h> */
#include "px_spawn.h"
#include <errno.h>
#include <fcntl.h>
#include <spawn.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "action.h"

int px_posix_spawnattr_init(px_posix_spawnattr_t *a)
{
    memset(a, 0, sizeof *a);
    sigemptyset(&a->sigdefault);
    sigemptyset(&a->sigmask);
    return 0;
}
