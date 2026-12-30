/* unsetenv - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include <errno.h>
#include <string.h>

extern char **environ;

int px_unsetenv(const char *name)
{
    size_t len;

    if (name == NULL || *name == '\0' || strchr(name, '=') != NULL) {
        errno = EINVAL;
        return -1;
    }
    len = strlen(name);
    for (char **e = environ; e != NULL && *e != NULL;) {
        if (strncmp(*e, name, len) == 0 && (*e)[len] == '=') {
            for (char **p = e; (p[0] = p[1]) != NULL; p++)
                ;
        } else {
            e++;
        }
    }
    return 0;
}
