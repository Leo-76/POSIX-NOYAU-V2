/* posix_spawn_file_actions_addopen - POSIX.1-2024, <spawn.h> */
#include "px_spawn.h"
#include <errno.h>
#include <fcntl.h>
#include <spawn.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "action.h"

int px_posix_spawn_file_actions_addopen(px_posix_spawn_file_actions_t *a, int fd, const char *restrict path, int oflag, mode_t mode)
{
    if (fd < 0)
        return EBADF;
    return px_spawn_add(a, (struct px_spawn_action){.kind = PX_SPAWN_OPEN, .fd = fd, .fd2 = -1, .oflag = oflag, .mode = mode}, path);
}
