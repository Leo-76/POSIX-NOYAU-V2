/* fegetenv - POSIX.1-2024, <fenv.h> */
#include "px_fenv.h"
#include "env.h"

int px_fegetenv(px_fenv_t *out)
{
    __asm__ volatile ("fnstenv %0" : "=m"(out->x87));
    __asm__ volatile ("fldenv %0" : : "m"(out->x87));    /* fnstenv masks traps */
    out->mxcsr = px_read_mxcsr();
    return 0;
}
