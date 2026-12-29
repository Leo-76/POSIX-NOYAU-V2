/* strtok_r - POSIX.1-2024, <string.h> */
#include "px_string.h"

char *px_strtok_r(char *restrict s, const char *restrict sep, char **restrict state)
{
    char *end;

    if (s == NULL)
        s = *state;
    if (s == NULL)
        return NULL;
    s += px_strspn(s, sep);
    if (*s == '\0') {
        *state = NULL;
        return NULL;
    }
    end = s + px_strcspn(s, sep);
    if (*end != '\0')
        *end++ = '\0';
    else
        end = NULL;
    *state = end;
    return s;
}
