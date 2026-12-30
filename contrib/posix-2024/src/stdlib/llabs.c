/* llabs - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"

long long px_llabs(long long v)
{
    return v < 0 ? -v : v;
}
