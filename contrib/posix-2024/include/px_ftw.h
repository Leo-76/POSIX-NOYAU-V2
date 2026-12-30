/* <ftw.h>; every function is prefixed with px_. */
#ifndef PX_FTW_H
#define PX_FTW_H

#include <ftw.h>
#include <sys/stat.h>

int px_nftw(const char *path, int (*fn)(const char *, const struct stat *, int, struct FTW *), int max_open, int flags);

#endif
