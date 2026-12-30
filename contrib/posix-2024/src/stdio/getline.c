/* getline - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include "internal.h"

ssize_t px_getline(char **restrict line, size_t *restrict cap, px_FILE *restrict f)
{
    return px_getdelim(line, cap, '\n', f);
}
