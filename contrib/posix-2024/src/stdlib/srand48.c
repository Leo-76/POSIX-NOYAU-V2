/* srand48 - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include "rand48.h"

void px_srand48(long seed)
{
    px_x48 = ((uint64_t)(uint32_t)seed << 16) | 0x330e;
    px_a48 = 0x5deece66dULL;
    px_c48 = 0xb;
}
