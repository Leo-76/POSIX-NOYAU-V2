/* setstate - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include "random.h"

char *px_setstate(char *state)
{
    char *old = px_random_state;

    px_random_state = state;
    return old;
}
