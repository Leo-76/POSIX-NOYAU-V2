/* Maps a semaphore name to its file. */
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include "named.h"

int px_sem_path(const char *name, char path[PX_SEM_PATH])
{
    while (*name == '/')
        name++;
    if (*name == '\0' || strchr(name, '/') != NULL) {
        errno = EINVAL;
        return -1;
    }
    if (strlen(name) > 250) {
        errno = ENAMETOOLONG;
        return -1;
    }
    snprintf(path, PX_SEM_PATH, "/dev/shm/pxsem.%s", name);
    return 0;
}
