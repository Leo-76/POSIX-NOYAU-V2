/* <grp.h>; every function is prefixed with px_. */
#ifndef PX_GRP_H
#define PX_GRP_H

#include <grp.h>
#include <stddef.h>
#include <sys/types.h>

void px_endgrent(void);
struct group *px_getgrent(void);
struct group *px_getgrgid(gid_t id);
int px_getgrgid_r(gid_t id, struct group *out, char *buf, size_t size, struct group **result);
struct group *px_getgrnam(const char *name);
int px_getgrnam_r(const char *name, struct group *out, char *buf, size_t size, struct group **result);
void px_setgrent(void);

#endif
