/* globfree - POSIX.1-2024, <glob.h> */
#include "px_glob.h"
#include <glob.h>
#include <stdlib.h>

void px_globfree(glob_t *g)
{
    if (g->gl_pathv != NULL) {
        for (size_t i = 0; i < g->gl_pathc; i++)
            free(g->gl_pathv[g->gl_offs + i]);
        free(g->gl_pathv);
    }
    g->gl_pathv = NULL;
    g->gl_pathc = 0;
}
