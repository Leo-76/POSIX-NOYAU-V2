/* realpath - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* out must hold PATH_MAX bytes; NULL means allocate it with malloc. */
char *px_realpath(const char *restrict path, char *restrict out)
{
    char done[PATH_MAX], todo[PATH_MAX], target[PATH_MAX];
    size_t len = 0;
    int links = 0;
    struct stat st;
    char *p;

    if (path == NULL) {
        errno = EINVAL;
        return NULL;
    }
    if (*path == '\0') {
        errno = ENOENT;
        return NULL;
    }
    if (strlen(path) >= sizeof todo)
        goto too_long;
    strcpy(todo, path);
    if (*path != '/') {
        if (getcwd(done, sizeof done) == NULL)
            return NULL;
        len = strcmp(done, "/") == 0 ? 0 : strlen(done);
    }
    done[len] = '\0';

    for (p = todo; *p != '\0';) {
        size_t n, rest;
        ssize_t got;

        p += strspn(p, "/");
        n = strcspn(p, "/");
        if (n == 0)
            break;
        if (n == 1 && p[0] == '.') {
            p += n;
            continue;
        }
        if (n == 2 && p[0] == '.' && p[1] == '.') {
            while (len > 0 && done[--len] != '/')
                ;
            done[len] = '\0';
            p += n;
            continue;
        }
        if (len + n + 2 > sizeof done)
            goto too_long;
        done[len] = '/';
        memcpy(done + len + 1, p, n);
        done[len + n + 1] = '\0';
        p += n;
        if (lstat(done, &st) != 0)
            return NULL;
        if (!S_ISLNK(st.st_mode)) {
            if (*p == '/' && !S_ISDIR(st.st_mode)) {
                errno = ENOTDIR;
                return NULL;
            }
            len += n + 1;
            continue;
        }
        if (++links > 40) {
            errno = ELOOP;
            return NULL;
        }
        got = readlink(done, target, sizeof target);
        if (got < 0)
            return NULL;
        rest = strlen(p);
        if ((size_t)got + rest >= sizeof todo)
            goto too_long;
        /* the link text replaces the component, followed by what was left */
        memmove(todo + got, p, rest + 1);
        memcpy(todo, target, (size_t)got);
        p = todo;
        if (todo[0] == '/')
            len = 0;
        done[len] = '\0';
    }
    if (len == 0)
        strcpy(done, "/");
    if (out == NULL)
        return strdup(done);
    return strcpy(out, done);

too_long:
    errno = ENAMETOOLONG;
    return NULL;
}
