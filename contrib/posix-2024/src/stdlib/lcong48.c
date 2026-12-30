/* lcong48 - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include "rand48.h"

void px_lcong48(unsigned short p[7])
{
    px_x48 = (uint64_t)p[0] | (uint64_t)p[1] << 16 | (uint64_t)p[2] << 32;
    px_a48 = (uint64_t)p[3] | (uint64_t)p[4] << 16 | (uint64_t)p[5] << 32;
    px_c48 = p[6];
}
