/* Objects used by the px_posix_spawn functions. */
#ifndef PX_SPAWN_TYPES_H
#define PX_SPAWN_TYPES_H

#include <sched.h>
#include <signal.h>
#include <sys/types.h>

typedef struct {
    short flags;
    pid_t pgroup;
    sigset_t sigdefault, sigmask;
    int schedpolicy;
    struct sched_param schedparam;
} px_posix_spawnattr_t;

struct px_spawn_action;

typedef struct {
    int used, size;
    struct px_spawn_action *list;
} px_posix_spawn_file_actions_t;

#endif
