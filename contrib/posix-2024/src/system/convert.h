#ifndef PX_SYSTEM_CONVERT_H
#define PX_SYSTEM_CONVERT_H

#include <sys/statvfs.h>
#include <sys/vfs.h>

void px_statfs_convert(const struct statfs *in, struct statvfs *out);

#endif
