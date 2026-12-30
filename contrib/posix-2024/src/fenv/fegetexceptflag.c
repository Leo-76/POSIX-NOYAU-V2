/* fegetexceptflag - POSIX.1-2024, <fenv.h> */
#include "px_fenv.h"
#include "env.h"

int px_fegetexceptflag(fexcept_t *flags, int excepts)
{
    *flags = (fexcept_t)px_fetestexcept(excepts);
    return 0;
}
