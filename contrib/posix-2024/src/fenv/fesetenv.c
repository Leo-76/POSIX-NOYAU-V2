/* fesetenv - POSIX.1-2024, <fenv.h> */
#include "px_fenv.h"
#include <string.h>
#include "env.h"

int px_fesetenv(const px_fenv_t *env)
{
    px_fenv_t now;

    if (env == PX_FE_DFL_ENV) {
        px_fegetenv(&now);
        now.x87.control = 0x37f;
        now.x87.status &= (uint16_t)~FE_ALL_EXCEPT;
        now.mxcsr = 0x1f80;
        env = &now;
    }
    __asm__ volatile ("fldenv %0" : : "m"(env->x87));
    px_write_mxcsr(env->mxcsr);
    return 0;
}
