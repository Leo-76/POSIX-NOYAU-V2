/* rand_r - removed from POSIX.1-2024, kept for older programs. */
#include "px_stdlib.h"

int px_rand_r(unsigned *seed)
{
    unsigned x = *seed * 1103515245u + 12345u;

    *seed = x;
    return (int)(x >> 1 & 0x7fffffff);
}
