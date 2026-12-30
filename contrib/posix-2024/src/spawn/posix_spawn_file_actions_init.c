/* posix_spawn_file_actions_init - POSIX.1-2024, <spawn.h> */
#include "px_spawn.h"
#include <errno.h>
#include <fcntl.h>
#include <spawn.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "action.h"

int px_posix_spawn_file_actions_init(px_posix_spawn_file_actions_t *a)
{
    a->used = a->size = 0;
    a->list = NULL;
    return 0;
}
