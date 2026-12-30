/* posix_memalign - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include <errno.h>

int px_posix_memalign(void **out, size_t align, size_t size)
{
    int saved = errno;
    void *p;

    if (align < sizeof(void *) || (align & (align - 1)) != 0)
        return EINVAL;
    p = px_aligned_alloc(align, size);
    errno = saved;
    if (p == NULL)
        return ENOMEM;
    *out = p;
    return 0;
}
