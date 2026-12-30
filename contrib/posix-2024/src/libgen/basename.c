/* basename - POSIX.1-2024, <libgen.h> */
#include "px_libgen.h"
#include <string.h>

/* May modify path, as POSIX allows. */
char *px_basename(char *path)
{
    static char dot[] = ".";
    size_t n;
    char *slash;

    if (path == NULL || *path == '\0')
        return dot;
    n = strlen(path);
    while (n > 1 && path[n - 1] == '/')
        path[--n] = '\0';
    slash = strrchr(path, '/');
    return slash == NULL || slash[1] == '\0' ? path : slash + 1;
}
