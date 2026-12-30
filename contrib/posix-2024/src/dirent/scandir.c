/* scandir - POSIX.1-2024, <dirent.h> */
#include "px_dirent.h"
#include <errno.h>
#include <stdlib.h>
#include <string.h>

int px_scandir(const char *path, struct dirent ***out,
               int (*select)(const struct dirent *),
               int (*compar)(const struct dirent **, const struct dirent **))
{
    struct dirent **list = NULL, *e;
    size_t n = 0, cap = 0;
    int saved = errno, err;
    px_DIR *d = px_opendir(path);

    if (d == NULL)
        return -1;
    while (errno = 0, (e = px_readdir(d)) != NULL) {
        struct dirent *copy;

        if (select != NULL && !select(e))
            continue;
        if (n == cap) {
            struct dirent **grown = realloc(list, (cap = cap ? cap * 2 : 32) * sizeof *list);

            if (grown == NULL)
                goto fail;
            list = grown;
        }
        copy = malloc(e->d_reclen);
        if (copy == NULL)
            goto fail;
        memcpy(copy, e, e->d_reclen);
        list[n++] = copy;
    }
    if (errno != 0)
        goto fail;
    px_closedir(d);
    if (compar != NULL && n > 1)
        qsort(list, n, sizeof *list, (int (*)(const void *, const void *))compar);
    *out = list;
    errno = saved;
    return (int)n;

fail:
    err = errno;
    px_closedir(d);
    while (n > 0)
        free(list[--n]);
    free(list);
    errno = err;
    return -1;
}
