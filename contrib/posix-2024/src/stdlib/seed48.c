/* seed48 - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include "rand48.h"

unsigned short *px_seed48(unsigned short seed[3])
{
    static unsigned short old[3];

    old[0] = px_x48 & 0xffff;
    old[1] = (px_x48 >> 16) & 0xffff;
    old[2] = px_x48 >> 32;
    px_x48 = (uint64_t)seed[0] | (uint64_t)seed[1] << 16 | (uint64_t)seed[2] << 32;
    px_a48 = 0x5deece66dULL;
    px_c48 = 0xb;
    return old;
}
