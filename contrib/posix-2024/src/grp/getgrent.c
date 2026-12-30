/* getgrent - POSIX.1-2024, <grp.h> */
#include "px_grp.h"
#include <grp.h>
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include "parse.h"
#include "iter.h"

FILE *px_gr_iter;

struct group *px_getgrent(void)
{
    static struct group entry;
    static char *buf;
    static size_t size = 1024;
    int err;

    if (px_gr_iter == NULL && (px_gr_iter = fopen("/etc/group", "re")) == NULL)
        return NULL;
    for (;;) {
        char *grown = realloc(buf, size);

        if (grown == NULL)
            return NULL;
        buf = grown;
        err = px_gr_next(px_gr_iter, &entry, buf, size);
        if (err != ERANGE)
            break;
        size *= 2;
    }
    if (err == 0)
        return &entry;
    if (err != ENOENT)
        errno = err;
    return NULL;
}
