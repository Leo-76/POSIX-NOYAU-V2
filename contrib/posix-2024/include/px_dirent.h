/* <dirent.h>; every function is prefixed with px_. */
#ifndef PX_DIRENT_H
#define PX_DIRENT_H

#include <dirent.h>
#include <sys/types.h>

typedef struct px_dir px_DIR;

int px_alphasort(const struct dirent **a, const struct dirent **b);
int px_closedir(px_DIR *d);
int px_dirfd(px_DIR *d);
px_DIR *px_fdopendir(int fd);
px_DIR *px_opendir(const char *path);

ssize_t px_posix_getdents(int fd, void *buf, size_t n, int flags);
struct dirent *px_readdir(px_DIR *d);
void px_rewinddir(px_DIR *d);
int px_scandir(const char *path, struct dirent ***out, int (*select)(const struct dirent *), int (*compar)(const struct dirent **, const struct dirent **));
void px_seekdir(px_DIR *d, long loc);
long px_telldir(px_DIR *d);

int px_readdir_r(px_DIR *restrict d, struct dirent *restrict entry, struct dirent **restrict result);

#endif
