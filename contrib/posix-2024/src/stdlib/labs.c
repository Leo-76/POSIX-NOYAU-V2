/* labs - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"

long px_labs(long v)
{
    return v < 0 ? -v : v;
}
