/* ptsname - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include <errno.h>
#include <stddef.h>

char *px_ptsname(int fd)
{
    static char name[32];
    int err = px_ptsname_r(fd, name, sizeof name);

    if (err != 0) {
        errno = err;
        return NULL;
    }
    return name;
}
