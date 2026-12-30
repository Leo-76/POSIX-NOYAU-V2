/* fopen - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>
#include "internal.h"

px_FILE *px_fopen(const char *restrict path, const char *restrict mode)
{
    unsigned flags;
    int oflags, fd;
    px_FILE *f;

    if (px_io_mode(mode, &flags, &oflags) != 0)
        return NULL;
    f = px_io_new();
    if (f == NULL)
        return NULL;
    fd = open(path, oflags, 0666);
    if (fd < 0) {
        free(f);
        return NULL;
    }
    f->flags = flags;
    px_io_use_fd(f, fd);
    px_io_link(f);
    return f;
}
