/* glob - POSIX.1-2024, <glob.h> */
#include "px_glob.h"
#include <glob.h>
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "../../include/px_dirent.h"
#include "../../include/px_fnmatch.h"

struct walk {
    glob_t *g;
    int flags;
    int (*on_error)(const char *, int);
    char path[PATH_MAX];
    size_t capacity;
};

static int add(struct walk *w, const char *path, int is_dir)
{
    glob_t *g = w->g;
    size_t n = g->gl_offs + g->gl_pathc, len = strlen(path);
    char *copy;

    if (n + 2 > w->capacity) {
        size_t cap = (n + 2) * 2;
        char **grown = realloc(g->gl_pathv, cap * sizeof *grown);

        if (grown == NULL)
            return GLOB_NOSPACE;
        g->gl_pathv = grown;
        w->capacity = cap;
    }
    copy = malloc(len + 2);
    if (copy == NULL)
        return GLOB_NOSPACE;
    memcpy(copy, path, len + 1);
    if (is_dir && (w->flags & GLOB_MARK) && len > 0 && copy[len - 1] != '/')
        strcpy(copy + len, "/");
    g->gl_pathv[n] = copy;
    g->gl_pathv[n + 1] = NULL;
    g->gl_pathc++;
    return 0;
}

static int has_magic(const char *s, size_t n, int flags)
{
    for (size_t i = 0; i < n; i++) {
        if (s[i] == '*' || s[i] == '?' || s[i] == '[')
            return 1;
        if (s[i] == '\\' && !(flags & GLOB_NOESCAPE))
            i++;
    }
    return 0;
}

/* Matches `pattern` below the directory already in w->path (length `len`). */
static int expand(struct walk *w, size_t len, const char *pattern)
{
    size_t n, slashes;
    const char *rest;
    struct stat st;
    px_DIR *dir;
    struct dirent *e;
    char component[NAME_MAX * 2 + 2];
    int result = 0;

    n = strcspn(pattern, "/");
    slashes = strspn(pattern + n, "/");
    rest = pattern + n + slashes;

    if (!has_magic(pattern, n, w->flags)) {
        size_t at = len;

        for (size_t i = 0; i < n + slashes; i++) {
            if (i < n && pattern[i] == '\\' && !(w->flags & GLOB_NOESCAPE) && i + 1 < n)
                i++;
            if (at + 1 >= sizeof w->path)
                return 0;
            w->path[at++] = pattern[i];
        }
        w->path[at] = '\0';
        if (*rest != '\0')
            return expand(w, at, rest);
        if (lstat(w->path, &st) != 0)
            return 0;
        return add(w, w->path, stat(w->path, &st) == 0 && S_ISDIR(st.st_mode));
    }

    if (n >= sizeof component)
        return 0;
    memcpy(component, pattern, n);
    component[n] = '\0';
    w->path[len] = '\0';
    dir = px_opendir(len ? w->path : ".");
    if (dir == NULL) {
        if (errno == ENOENT || errno == ENOTDIR)
            return 0;
        if ((w->on_error != NULL && w->on_error(w->path, errno) != 0) || (w->flags & GLOB_ERR))
            return GLOB_ABORTED;
        return 0;
    }
    while (result == 0 && (e = px_readdir(dir)) != NULL) {
        size_t l = strlen(e->d_name);

        if (px_fnmatch(component, e->d_name, FNM_PERIOD | ((w->flags & GLOB_NOESCAPE) ? FNM_NOESCAPE : 0)) != 0)
            continue;
        if (len + l + slashes + 1 >= sizeof w->path)
            continue;
        memcpy(w->path + len, e->d_name, l + 1);
        if (slashes == 0) {
            result = add(w, w->path, stat(w->path, &st) == 0 && S_ISDIR(st.st_mode));
        } else if (stat(w->path, &st) == 0 && S_ISDIR(st.st_mode)) {
            memcpy(w->path + len + l, pattern + n, slashes);
            w->path[len + l + slashes] = '\0';
            result = *rest ? expand(w, len + l + slashes, rest) : add(w, w->path, 1);
        }
    }
    px_closedir(dir);
    return result;
}

static int compare(const void *a, const void *b)
{
    return strcoll(*(char *const *)a, *(char *const *)b);
}

int px_glob(const char *restrict pattern, int flags,
            int (*on_error)(const char *, int), glob_t *restrict g)
{
    struct walk w = {.g = g, .flags = flags, .on_error = on_error};
    size_t before, lead;
    int result;

    if (!(flags & GLOB_APPEND)) {
        g->gl_pathc = 0;
        g->gl_pathv = NULL;
        if (!(flags & GLOB_DOOFFS))
            g->gl_offs = 0;
        w.capacity = g->gl_offs + 1;
        g->gl_pathv = calloc(w.capacity, sizeof *g->gl_pathv);
        if (g->gl_pathv == NULL)
            return GLOB_NOSPACE;
    } else {
        w.capacity = g->gl_offs + g->gl_pathc + 1;
    }
    before = g->gl_pathc;
    lead = strspn(pattern, "/");
    if (lead >= sizeof w.path)
        return GLOB_NOMATCH;
    memcpy(w.path, pattern, lead);
    if (*pattern == '\0')
        result = 0;
    else if (pattern[lead] == '\0')
        result = add(&w, pattern, 1);
    else
        result = expand(&w, lead, pattern + lead);
    if (result == 0 && g->gl_pathc == before) {
        if (flags & GLOB_NOCHECK)
            return add(&w, pattern, 0);
        return GLOB_NOMATCH;
    }
    if (!(flags & GLOB_NOSORT) && g->gl_pathc - before > 1)
        qsort(g->gl_pathv + g->gl_offs + before, g->gl_pathc - before, sizeof(char *), compare);
    return result;
}
