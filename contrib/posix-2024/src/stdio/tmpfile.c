/* tmpfile - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <unistd.h>
#include "internal.h"

px_FILE *px_tmpfile(void)
{
    char name[] = "/tmp/pxtmpXXXXXX";
    int fd = mkstemp(name);
    px_FILE *f;

    if (fd < 0)
        return NULL;
    unlink(name);
    f = px_fdopen(fd, "w+");
    if (f == NULL)
        close(fd);
    return f;
}
