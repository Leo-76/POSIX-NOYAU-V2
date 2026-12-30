/* fesetexceptflag - POSIX.1-2024, <fenv.h> */
#include "px_fenv.h"
#include "env.h"

int px_fesetexceptflag(const fexcept_t *flags, int excepts)
{
    px_feclearexcept(excepts & ~*flags);
    px_write_mxcsr(px_read_mxcsr() | (*flags & (unsigned)excepts & FE_ALL_EXCEPT));
    return 0;
}
