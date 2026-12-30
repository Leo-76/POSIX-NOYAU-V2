/* <unistd.h>; every function is prefixed with px_. */
#ifndef PX_PROCESS_H
#define PX_PROCESS_H

#include <sys/types.h>
#include <unistd.h>

pid_t px__Fork(void);
size_t px_confstr(int name, char *buf, size_t len);
pid_t px_fork(void);
long px_fpathconf(int fd, int name);
long px_gethostid(void);
char *px_getlogin(void);
int px_getlogin_r(char *name, size_t size);
long px_pathconf(const char *path, int name);
int px_pthread_atfork(void (*prepare)(void), void (*parent)(void), void (*child)(void));
int px_setegid(gid_t id);
int px_seteuid(uid_t id);
int px_setgid(gid_t id);
int px_setregid(gid_t r, gid_t e);
int px_setresgid(gid_t r, gid_t e, gid_t s);
int px_setresuid(uid_t r, uid_t e, uid_t s);
int px_setreuid(uid_t r, uid_t e);
int px_setuid(uid_t id);
long px_sysconf(int name);

#endif
