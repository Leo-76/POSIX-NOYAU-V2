/* Floating-point environment as saved by the px_ functions (x86-64). */
#ifndef PX_FENV_TYPES_H
#define PX_FENV_TYPES_H

#include <stdint.h>

struct px_x87env {
    uint16_t control, pad0, status, pad1, tag, pad2;
    uint32_t rest[4];
};

typedef struct {
    struct px_x87env x87;
    uint32_t mxcsr;
} px_fenv_t;

#define PX_FE_DFL_ENV ((const px_fenv_t *)-1)

#endif
