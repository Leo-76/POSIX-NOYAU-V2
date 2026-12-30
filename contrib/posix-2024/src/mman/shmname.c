/* Shared by shm_open and shm_unlink. */
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include "shmname.h"

int px_shm_path(const char *name, char path[PX_SHM_PATH])
{
    while (*name == '/')
        name++;
    if (*name == '\0' || strchr(name, '/') != NULL || strcmp(name, ".") == 0
        || strcmp(name, "..") == 0) {
        errno = EINVAL;
        return -1;
    }
    if (strlen(name) > 255) {
        errno = ENAMETOOLONG;
        return -1;
    }
    snprintf(path, PX_SHM_PATH, "/dev/shm/%s", name);
    return 0;
}
