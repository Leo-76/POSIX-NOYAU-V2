/* <pwd.h>; every function is prefixed with px_. */
#ifndef PX_PWD_H
#define PX_PWD_H

#include <pwd.h>
#include <stddef.h>
#include <sys/types.h>

void px_endpwent(void);
struct passwd *px_getpwent(void);
struct passwd *px_getpwnam(const char *name);
int px_getpwnam_r(const char *name, struct passwd *out, char *buf, size_t size, struct passwd **result);
struct passwd *px_getpwuid(uid_t id);
int px_getpwuid_r(uid_t id, struct passwd *out, char *buf, size_t size, struct passwd **result);
void px_setpwent(void);

#endif
