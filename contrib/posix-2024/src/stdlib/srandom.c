/* srandom - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include <stdint.h>
#include <string.h>
#include "random.h"

void px_srandom(unsigned seed)
{
    uint64_t x = seed;

    memcpy(px_random_state, &x, sizeof x);
}
