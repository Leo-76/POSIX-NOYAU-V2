#ifndef PX_PATHCONF_H
#define PX_PATHCONF_H

#include <sys/vfs.h>

long px_pathconf_value(const struct statfs *fs, int name);

#endif
