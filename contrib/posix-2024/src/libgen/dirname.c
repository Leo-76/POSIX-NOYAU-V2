/* dirname - POSIX.1-2024, <libgen.h> */
#include "px_libgen.h"
#include <string.h>

/* May modify path, as POSIX allows. */
char *px_dirname(char *path)
{
    static char dot[] = ".";
    size_t n;

    if (path == NULL || *path == '\0')
        return dot;
    n = strlen(path);
    while (n > 1 && path[n - 1] == '/')        /* trailing slashes */
        n--;
    while (n > 0 && path[n - 1] != '/')        /* last component */
        n--;
    if (n == 0)
        return dot;
    while (n > 1 && path[n - 1] == '/')        /* separating slashes */
        n--;
    path[n] = '\0';
    return path;
}
