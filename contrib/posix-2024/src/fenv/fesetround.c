/* fesetround - POSIX.1-2024, <fenv.h> */
#include "px_fenv.h"
#include "env.h"

int px_fesetround(int mode)
{
    uint16_t cw;

    if (mode != FE_TONEAREST && mode != FE_DOWNWARD && mode != FE_UPWARD && mode != FE_TOWARDZERO)
        return -1;
    __asm__ volatile ("fnstcw %0" : "=m"(cw));
    cw = (uint16_t)((cw & ~0xc00) | mode);
    __asm__ volatile ("fldcw %0" : : "m"(cw));
    px_write_mxcsr((px_read_mxcsr() & ~0x6000u) | (unsigned)mode << 3);
    return 0;
}
