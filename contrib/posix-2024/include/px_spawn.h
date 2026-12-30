/* <spawn.h>; every function is prefixed with px_. */
#ifndef PX_SPAWN_H
#define PX_SPAWN_H

#include <px_spawn_types.h>

int px_posix_spawn(pid_t *restrict pid, const char *restrict path, const px_posix_spawn_file_actions_t *actions, const px_posix_spawnattr_t *restrict attr, char *const argv[restrict], char *const envp[restrict]);
int px_posix_spawn_file_actions_addchdir(px_posix_spawn_file_actions_t *a, const char *restrict path);
int px_posix_spawn_file_actions_addclose(px_posix_spawn_file_actions_t *a, int fd);
int px_posix_spawn_file_actions_adddup2(px_posix_spawn_file_actions_t *a, int fd, int newfd);
int px_posix_spawn_file_actions_addfchdir(px_posix_spawn_file_actions_t *a, int fd);
int px_posix_spawn_file_actions_addopen(px_posix_spawn_file_actions_t *a, int fd, const char *restrict path, int oflag, mode_t mode);
int px_posix_spawn_file_actions_destroy(px_posix_spawn_file_actions_t *a);
int px_posix_spawn_file_actions_init(px_posix_spawn_file_actions_t *a);
int px_posix_spawnattr_destroy(px_posix_spawnattr_t *a);
int px_posix_spawnattr_getflags(const px_posix_spawnattr_t *restrict a, short *restrict out);
int px_posix_spawnattr_getpgroup(const px_posix_spawnattr_t *restrict a, pid_t *restrict out);
int px_posix_spawnattr_getschedparam(const px_posix_spawnattr_t *restrict a, struct sched_param *restrict out);
int px_posix_spawnattr_getschedpolicy(const px_posix_spawnattr_t *restrict a, int *restrict out);
int px_posix_spawnattr_getsigdefault(const px_posix_spawnattr_t *restrict a, sigset_t *restrict out);
int px_posix_spawnattr_getsigmask(const px_posix_spawnattr_t *restrict a, sigset_t *restrict out);
int px_posix_spawnattr_init(px_posix_spawnattr_t *a);
int px_posix_spawnattr_setflags(px_posix_spawnattr_t *a, short flags);
int px_posix_spawnattr_setpgroup(px_posix_spawnattr_t *a, pid_t v);
int px_posix_spawnattr_setschedparam(px_posix_spawnattr_t *a, const struct sched_param *restrict v);
int px_posix_spawnattr_setschedpolicy(px_posix_spawnattr_t *a, int v);
int px_posix_spawnattr_setsigdefault(px_posix_spawnattr_t *a, const sigset_t *restrict v);
int px_posix_spawnattr_setsigmask(px_posix_spawnattr_t *a, const sigset_t *restrict v);
int px_posix_spawnp(pid_t *restrict pid, const char *restrict file, const px_posix_spawn_file_actions_t *actions, const px_posix_spawnattr_t *restrict attr, char *const argv[restrict], char *const envp[restrict]);

#endif
