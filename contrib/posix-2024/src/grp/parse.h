#ifndef PX_GRPARSE_H
#define PX_GRPARSE_H

#include <grp.h>
#include <stdio.h>

int px_gr_next(FILE *f, struct group *out, char *buf, size_t size);
int px_gr_find(const char *name, gid_t gid, struct group *out, char *buf,
               size_t size, struct group **result);
struct group *px_gr_static(const char *name, gid_t gid);

#endif
