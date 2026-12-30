/* fdopendir - POSIX.1-2024, <dirent.h> */
#include "px_dirent.h"
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>
#include "dir.h"

px_DIR *px_fdopendir(int fd)
{
    struct stat st;
    px_DIR *d;

    if (fstat(fd, &st) != 0)
        return NULL;
    if (!S_ISDIR(st.st_mode)) {
        errno = ENOTDIR;
        return NULL;
    }
    d = malloc(sizeof *d);
    if (d == NULL)
        return NULL;
    fcntl(fd, F_SETFD, FD_CLOEXEC);
    d->fd = fd;
    d->pos = d->len = 0;
    d->tell = lseek(fd, 0, SEEK_CUR);
    return d;
}
