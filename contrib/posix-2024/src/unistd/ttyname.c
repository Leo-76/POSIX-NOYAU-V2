/* ttyname - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <errno.h>
#include <stddef.h>

char *px_ttyname(int fd)
{
    static char name[4096];
    int err = px_ttyname_r(fd, name, sizeof name);

    if (err != 0) {
        errno = err;
        return NULL;
    }
    return name;
}
