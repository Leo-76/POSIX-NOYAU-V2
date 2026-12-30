/* getpwent - POSIX.1-2024, <pwd.h> */
#include "px_pwd.h"
#include <pwd.h>
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include "parse.h"
#include "iter.h"

FILE *px_pw_iter;

struct passwd *px_getpwent(void)
{
    static struct passwd entry;
    static char *buf;
    static size_t size = 1024;
    int err;

    if (px_pw_iter == NULL && (px_pw_iter = fopen("/etc/passwd", "re")) == NULL)
        return NULL;
    for (;;) {
        char *grown = realloc(buf, size);

        if (grown == NULL)
            return NULL;
        buf = grown;
        err = px_pw_next(px_pw_iter, &entry, buf, size);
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
