/* mrand48 - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include "rand48.h"

long px_mrand48(void)
{
    return (long)(int32_t)(px_next48() >> 16);
}
