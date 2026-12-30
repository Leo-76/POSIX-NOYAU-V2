/* srand - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include "rand.h"

void px_srand(unsigned seed)
{
    px_rand_state = seed;
}
