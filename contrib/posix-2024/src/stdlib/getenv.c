/* getenv - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include <string.h>

extern char **environ;

char *px_getenv(const char *name)
{
    size_t len = strlen(name);

    if (len == 0 || strchr(name, '=') != NULL || environ == NULL)
        return NULL;
    for (char **e = environ; *e != NULL; e++)
        if (strncmp(*e, name, len) == 0 && (*e)[len] == '=')
            return *e + len + 1;
    return NULL;
}
