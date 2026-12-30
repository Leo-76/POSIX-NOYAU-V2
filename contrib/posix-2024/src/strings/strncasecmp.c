/* strncasecmp - POSIX.1-2024, <strings.h> */
#include "px_strings.h"
#include <ctype.h>

int px_strncasecmp(const char *a, const char *b, size_t n)
{
    for (; n--; a++, b++) {
        int x = tolower((unsigned char)*a), y = tolower((unsigned char)*b);

        if (x != y || x == '\0')
            return x - y;
    }
    return 0;
}
