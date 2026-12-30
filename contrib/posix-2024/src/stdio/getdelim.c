/* getdelim - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include "internal.h"

ssize_t px_getdelim(char **restrict line, size_t *restrict cap, int delim, px_FILE *restrict f)
{
    size_t n = 0;
    int c = 0;

    if (line == NULL || cap == NULL) {
        errno = EINVAL;
        return -1;
    }
    px_flockfile(f);
    while (c != delim && (c = px_io_getc(f)) != EOF) {
        if (*line == NULL || n + 2 > *cap) {
            size_t wanted = *line == NULL || *cap < 64 ? 128 : *cap * 2;
            char *grown = realloc(*line, wanted);

            if (grown == NULL) {
                f->flags |= PX_F_ERR;
                px_funlockfile(f);
                return -1;
            }
            *line = grown;
            *cap = wanted;
        }
        (*line)[n++] = (char)c;
    }
    px_funlockfile(f);
    if (n == 0)
        return -1;
    (*line)[n] = '\0';
    return (ssize_t)n;
}
