/* opendir - POSIX.1-2024, <dirent.h> */
#include "px_dirent.h"
#include <fcntl.h>
#include <stddef.h>
#include <unistd.h>

px_DIR *px_opendir(const char *path)
{
    int fd = open(path, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    px_DIR *d;

    if (fd < 0)
        return NULL;
    d = px_fdopendir(fd);
    if (d == NULL)
        close(fd);
    return d;
}
