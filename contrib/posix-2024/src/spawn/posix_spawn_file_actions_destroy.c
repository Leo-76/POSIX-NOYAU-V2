/* posix_spawn_file_actions_destroy - POSIX.1-2024, <spawn.h> */
#include "px_spawn.h"
#include <errno.h>
#include <fcntl.h>
#include <spawn.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "action.h"

int px_posix_spawn_file_actions_destroy(px_posix_spawn_file_actions_t *a)
{
    for (int i = 0; i < a->used; i++)
        free(a->list[i].path);
    free(a->list);
    a->list = NULL;
    a->used = a->size = 0;
    return 0;
}
