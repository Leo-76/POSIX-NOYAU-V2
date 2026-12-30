#ifndef PX_FENV_ENV_H
#define PX_FENV_ENV_H

#include <fenv.h>
#include "px_fenv_types.h"

/* Exception flags and rounding live in both the SSE and x87 units. */
static inline unsigned px_read_mxcsr(void)
{
    unsigned v;

    __asm__ volatile ("stmxcsr %0" : "=m"(v));
    return v;
}

static inline void px_write_mxcsr(unsigned v)
{
    __asm__ volatile ("ldmxcsr %0" : : "m"(v));
}

static inline unsigned px_read_fsw(void)
{
    uint16_t v;

    __asm__ volatile ("fnstsw %0" : "=m"(v));
    return v;
}

#endif
