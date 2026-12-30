#ifndef PX_PWPARSE_H
#define PX_PWPARSE_H

#include <pwd.h>
#include <stdio.h>

/* Reads the next valid entry into buf. 0, ENOENT at end of file, or an error. */
int px_pw_next(FILE *f, struct passwd *out, char *buf, size_t size);
int px_pw_find(const char *name, uid_t uid, struct passwd *out, char *buf,
               size_t size, struct passwd **result);
/* Lookup into static storage, growing it as needed. */
struct passwd *px_pw_static(const char *name, uid_t uid);

#endif
