/* fetestexcept - POSIX.1-2024, <fenv.h> */
#include "px_fenv.h"
#include "env.h"

int px_fetestexcept(int excepts)
{
    return (int)((px_read_mxcsr() | px_read_fsw()) & (unsigned)excepts & FE_ALL_EXCEPT);
}
