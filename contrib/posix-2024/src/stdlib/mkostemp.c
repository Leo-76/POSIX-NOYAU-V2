/* mkostemp - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include "temp.h"

int px_mkostemp(char *tmpl, int flags)
{
    size_t len = strlen(tmpl);

    for (int attempt = 0; attempt < 100; attempt++) {
        int fd;

        if (attempt > 0)
            memcpy(tmpl + len - 6, "XXXXXX", 6);
        if (px_fill_template(tmpl) != 0)
            return -1;
        fd = open(tmpl, (flags & ~O_ACCMODE) | O_RDWR | O_CREAT | O_EXCL, 0600);
        if (fd >= 0 || errno != EEXIST)
            return fd;
    }
    return -1;
}
