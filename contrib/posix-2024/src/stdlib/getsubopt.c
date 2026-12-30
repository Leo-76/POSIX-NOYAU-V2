/* getsubopt - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include <string.h>

int px_getsubopt(char **restrict option, char *const *restrict tokens,
                 char **restrict value)
{
    char *start = *option;
    char *end = start + strcspn(start, ",");
    char *eq = memchr(start, '=', (size_t)(end - start));
    size_t len = (size_t)((eq ? eq : end) - start);

    if (*end != '\0')
        *end++ = '\0';
    *option = end;
    for (int i = 0; tokens[i] != NULL; i++)
        if (strncmp(tokens[i], start, len) == 0 && tokens[i][len] == '\0') {
            *value = eq ? eq + 1 : NULL;
            return i;
        }
    *value = start;
    return -1;
}
