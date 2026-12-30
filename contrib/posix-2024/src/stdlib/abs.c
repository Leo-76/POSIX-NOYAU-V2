/* abs - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"

int px_abs(int v)
{
    return v < 0 ? -v : v;
}
