/* putenv - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include <errno.h>
#include <stdlib.h>
#include <string.h>

extern char **environ;

/* Stores the caller's string itself, as POSIX requires. */
int px_putenv(char *string)
{
    const char *eq = strchr(string, '=');
    size_t len, n = 0;
    char **grown;

    if (eq == NULL || eq == string) {
        errno = EINVAL;
        return -1;
    }
    len = (size_t)(eq - string) + 1;
    for (; environ != NULL && environ[n] != NULL; n++)
        if (strncmp(environ[n], string, len) == 0) {
            environ[n] = string;
            return 0;
        }
    /* The previous array may still be in use elsewhere, so it is not freed. */
    grown = malloc((n + 2) * sizeof *grown);
    if (grown == NULL)
        return -1;
    if (n != 0)
        memcpy(grown, environ, n * sizeof *grown);
    grown[n] = string;
    grown[n + 1] = NULL;
    environ = grown;
    return 0;
}
