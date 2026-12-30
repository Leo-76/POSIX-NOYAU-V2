/* fegetround - POSIX.1-2024, <fenv.h> */
#include "px_fenv.h"
#include "env.h"

int px_fegetround(void)
{
    return (int)((px_read_mxcsr() >> 3) & 0xc00);
}
