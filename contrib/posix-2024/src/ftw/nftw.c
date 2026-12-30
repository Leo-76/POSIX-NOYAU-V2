/* nftw - POSIX.1-2024, <ftw.h> */
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <ftw.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "px_ftw.h"

struct walk {
    int (*fn)(const char *, const struct stat *, int, struct FTW *);
    int flags, max_open;
    dev_t device;
    char path[PATH_MAX];
    /* ancestors, to detect cycles when following links */
    struct ancestor {
        struct ancestor *up;
        dev_t dev;
        ino_t ino;
    } *chain;
};

static int call(struct walk *w, const struct stat *st, int type, int base, int level)
{
    struct FTW info = {base, level};

    return w->fn(w->path, st, type, &info);
}

/* The names of a directory, so that no descriptor stays open during recursion. */
static char *list_names(const char *path, size_t *len)
{
    DIR *d = opendir(path);
    char *names = NULL, *grown;
    size_t used = 0, size = 0;
    struct dirent *e;

    if (d == NULL)
        return NULL;
    names = malloc(size = 256);
    while (names != NULL && (e = readdir(d)) != NULL) {
        size_t n = strlen(e->d_name) + 1;

        if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0)
            continue;
        if (used + n > size) {
            size = (used + n) * 2;
            grown = realloc(names, size);
            if (grown == NULL) {
                free(names);
                names = NULL;
                break;
            }
            names = grown;
        }
        memcpy(names + used, e->d_name, n);
        used += n;
    }
    closedir(d);
    *len = used;
    return names;
}

static int visit(struct walk *w, size_t len, int base, int level)
{
    struct stat st;
    struct ancestor me, *a;
    char *names;
    size_t count, at;
    int type, r = 0, saved_dir = -1;
    const char *here = (w->flags & FTW_CHDIR) && level > 0 ? w->path + base : w->path;

    if ((w->flags & FTW_PHYS ? lstat(here, &st) : stat(here, &st)) != 0) {
        int error = errno;

        if (!(w->flags & FTW_PHYS) && lstat(here, &st) == 0 && S_ISLNK(st.st_mode))
            return call(w, &st, FTW_SLN, base, level);
        if (level > 0 && error == EACCES)
            return call(w, &st, FTW_NS, base, level);
        errno = error;
        return -1;
    }
    if (level == 0)
        w->device = st.st_dev;
    else if ((w->flags & FTW_MOUNT) && st.st_dev != w->device)
        return 0;
#ifdef FTW_XDEV
    else if ((w->flags & FTW_XDEV) && st.st_dev != w->device)
        return 0;
#endif
    if (S_ISLNK(st.st_mode))
        return call(w, &st, FTW_SL, base, level);
    if (!S_ISDIR(st.st_mode))
        return call(w, &st, FTW_F, base, level);
    for (a = w->chain; a != NULL; a = a->up)
        if (a->dev == st.st_dev && a->ino == st.st_ino)
            return 0;
    names = list_names(here, &count);
    if (names == NULL) {
        if (errno == EACCES)
            return call(w, &st, FTW_DNR, base, level);
        return -1;
    }
    type = w->flags & FTW_DEPTH ? FTW_DP : FTW_D;
    if (type == FTW_D && (r = call(w, &st, type, base, level)) != 0)
        goto done;
    if (w->flags & FTW_CHDIR) {
        saved_dir = open(".", O_RDONLY | O_DIRECTORY | O_CLOEXEC);
        if (saved_dir < 0 || chdir(here) != 0) {
            r = -1;
            goto done;
        }
    }
    me = (struct ancestor){w->chain, st.st_dev, st.st_ino};
    w->chain = &me;
    for (at = 0; at < count && r == 0; at += strlen(names + at) + 1) {
        size_t n = strlen(names + at), slash = len > 0 && w->path[len - 1] != '/';

        if (len + slash + n + 1 > sizeof w->path) {
            errno = ENAMETOOLONG;
            r = -1;
            break;
        }
        if (slash)
            w->path[len] = '/';
        memcpy(w->path + len + slash, names + at, n + 1);
        r = visit(w, len + slash + n, (int)(len + slash), level + 1);
        w->path[len] = '\0';
    }
    w->chain = me.up;
    if (saved_dir >= 0 && fchdir(saved_dir) != 0 && r == 0)
        r = -1;
    if (r == 0 && type == FTW_DP)
        r = call(w, &st, type, base, level);
done:
    if (saved_dir >= 0)
        close(saved_dir);
    free(names);
    return r;
}

int px_nftw(const char *path, int (*fn)(const char *, const struct stat *, int, struct FTW *),
            int max_open, int flags)
{
    struct walk *w;
    size_t len = strlen(path);
    int base, r, saved_dir = -1;

    if (len == 0 || len >= PATH_MAX) {
        errno = len == 0 ? ENOENT : ENAMETOOLONG;
        return -1;
    }
    w = calloc(1, sizeof *w);
    if (w == NULL)
        return -1;
    w->fn = fn;
    w->flags = flags;
    w->max_open = max_open;
    memcpy(w->path, path, len + 1);
    while (len > 1 && w->path[len - 1] == '/')
        w->path[--len] = '\0';
    base = (int)len;
    while (base > 0 && w->path[base - 1] != '/')
        base--;
    if (flags & FTW_CHDIR) {                /* the root is visited from its parent */
        saved_dir = open(".", O_RDONLY | O_DIRECTORY | O_CLOEXEC);
        if (saved_dir < 0) {
            free(w);
            return -1;
        }
    }
    r = visit(w, len, base, 0);
    if (saved_dir >= 0) {
        if (fchdir(saved_dir) != 0)
            r = -1;
        close(saved_dir);
    }
    free(w);
    return r;
}
