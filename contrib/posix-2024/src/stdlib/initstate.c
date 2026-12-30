/* initstate - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include <errno.h>
#include "random.h"

char *px_initstate(unsigned seed, char *state, size_t size)
{
    char *old = px_random_state;

    if (size < 8) {
        errno = EINVAL;
        return NULL;
    }
    px_random_state = state;
    px_srandom(seed);
    return old;
}
