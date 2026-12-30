#ifndef PX_SPAWN_ACTION_H
#define PX_SPAWN_ACTION_H

#include <sys/types.h>
#include "px_spawn_types.h"

enum px_spawn_kind { PX_SPAWN_CLOSE, PX_SPAWN_DUP2, PX_SPAWN_OPEN, PX_SPAWN_CHDIR, PX_SPAWN_FCHDIR };

struct px_spawn_action {
    enum px_spawn_kind kind;
    int fd, fd2, oflag;
    mode_t mode;
    char *path;                     /* owned copy */
};

int px_spawn_add(px_posix_spawn_file_actions_t *a, struct px_spawn_action item, const char *path);
int px_spawn_run(pid_t *pid, const char *file, int search, const px_posix_spawn_file_actions_t *actions,
                 const px_posix_spawnattr_t *attr, char *const argv[], char *const envp[]);

#endif
