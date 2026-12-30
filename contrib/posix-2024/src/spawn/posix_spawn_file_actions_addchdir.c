/* posix_spawn_file_actions_addchdir - POSIX.1-2024, <spawn.h> */
#include "px_spawn.h"
#include <errno.h>
#include <fcntl.h>
#include <spawn.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "action.h"

int px_posix_spawn_file_actions_addchdir(px_posix_spawn_file_actions_t *a, const char *restrict path)
{
    return px_spawn_add(a, (struct px_spawn_action){.kind = PX_SPAWN_CHDIR, .fd = -1, .fd2 = -1}, path);
}
