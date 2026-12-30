#ifndef PX_RAND48_H
#define PX_RAND48_H

#include <stdint.h>

extern uint64_t px_x48, px_a48;
extern uint16_t px_c48;

/* Advances a 48-bit state given as three 16-bit words and returns it. */
uint64_t px_step48(unsigned short x[3]);
uint64_t px_next48(void);

#endif
