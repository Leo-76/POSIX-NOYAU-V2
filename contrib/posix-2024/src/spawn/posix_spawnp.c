/* posix_spawnp - POSIX.1-2024, <spawn.h> */
#include "px_spawn.h"
#include <errno.h>
#include <fcntl.h>
#include <spawn.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "action.h"

int px_posix_spawnp(pid_t *restrict pid, const char *restrict file, const px_posix_spawn_file_actions_t *actions,
                    const px_posix_spawnattr_t *restrict attr, char *const argv[restrict], char *const envp[restrict])
{
    return px_spawn_run(pid, file, 1, actions, attr, argv, envp);
}
