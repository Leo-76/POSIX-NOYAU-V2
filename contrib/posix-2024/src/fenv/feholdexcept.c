/* feholdexcept - POSIX.1-2024, <fenv.h> */
#include "px_fenv.h"
#include "env.h"

int px_feholdexcept(px_fenv_t *env)
{
    px_fegetenv(env);
    px_feclearexcept(FE_ALL_EXCEPT);
    px_write_mxcsr(px_read_mxcsr() | 0x1f80);       /* mask every trap */
    return 0;
}
