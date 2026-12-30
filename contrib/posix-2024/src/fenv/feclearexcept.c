/* feclearexcept - POSIX.1-2024, <fenv.h> */
#include "px_fenv.h"
#include "env.h"

int px_feclearexcept(int excepts)
{
    struct px_x87env env;
    unsigned mask = (unsigned)excepts & FE_ALL_EXCEPT;

    __asm__ volatile ("fnstenv %0" : "=m"(env));
    env.status &= (uint16_t)~mask;
    __asm__ volatile ("fldenv %0" : : "m"(env));
    px_write_mxcsr(px_read_mxcsr() & ~mask);
    return 0;
}
