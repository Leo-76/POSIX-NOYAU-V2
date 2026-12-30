/* setenv - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include <errno.h>
#include <stdlib.h>
#include <string.h>

int px_setenv(const char *name, const char *value, int overwrite)
{
    size_t n, v;
    char *entry;

    if (name == NULL || *name == '\0' || strchr(name, '=') != NULL) {
        errno = EINVAL;
        return -1;
    }
    if (!overwrite && px_getenv(name) != NULL)
        return 0;
    n = strlen(name);
    v = strlen(value);
    entry = malloc(n + v + 2);
    if (entry == NULL)
        return -1;
    memcpy(entry, name, n);
    entry[n] = '=';
    memcpy(entry + n + 1, value, v + 1);
    return px_putenv(entry);
}
