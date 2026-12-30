/* calloc - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include <errno.h>
#include <stdint.h>
#include <string.h>

void *px_calloc(size_t n, size_t size)
{
    void *p;

    if (size != 0 && n > SIZE_MAX / size) {
        errno = ENOMEM;
        return NULL;
    }
    p = px_malloc(n * size);
    if (p != NULL)
        memset(p, 0, n * size);
    return p;
}
