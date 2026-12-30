/* rand48 - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include "rand48.h"

/* X(n+1) = (a * X(n) + c) mod 2^48, with the constants fixed by POSIX. */
uint64_t px_x48 = 0x1234abcd330eULL, px_a48 = 0x5deece66dULL;
uint16_t px_c48 = 0xb;

#define MASK48 ((1ULL << 48) - 1)

uint64_t px_next48(void)
{
    px_x48 = (px_a48 * px_x48 + px_c48) & MASK48;
    return px_x48;
}

uint64_t px_step48(unsigned short x[3])
{
    uint64_t v = (uint64_t)x[0] | (uint64_t)x[1] << 16 | (uint64_t)x[2] << 32;

    v = (px_a48 * v + px_c48) & MASK48;
    x[0] = v & 0xffff;
    x[1] = (v >> 16) & 0xffff;
    x[2] = v >> 32;
    return v;
}
