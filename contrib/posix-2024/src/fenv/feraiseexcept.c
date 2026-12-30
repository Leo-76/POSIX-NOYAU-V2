/* feraiseexcept - POSIX.1-2024, <fenv.h> */
#include "px_fenv.h"
#include "env.h"

/* Sets the flags; traps are not enabled by this library. */
int px_feraiseexcept(int excepts)
{
    px_write_mxcsr(px_read_mxcsr() | ((unsigned)excepts & FE_ALL_EXCEPT));
    return 0;
}
