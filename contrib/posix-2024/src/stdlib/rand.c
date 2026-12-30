/* rand - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include "rand.h"

unsigned long long px_rand_state = 1;

/* 64-bit linear congruential generator; returns the high 31 bits. */
int px_rand(void)
{
    px_rand_state = px_rand_state * 6364136223846793005ULL + 1;
    return (int)(px_rand_state >> 33);
}
