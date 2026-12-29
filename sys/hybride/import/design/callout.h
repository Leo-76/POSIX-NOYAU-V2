/* Timing wheel for delayed calls (ch. 3). */
#include <stdint.h>
#define CW_SIZE 256
struct callout { struct callout *next, **prevp; uint64_t when; void (*fn)(void *); void *arg; };
struct wheel { uint64_t now; struct callout *slot[CW_SIZE]; };
void callout_reset(struct wheel *w, struct callout *c, uint64_t ticks, void (*fn)(void *), void *arg);
int callout_stop(struct callout *c);
void callout_tick(struct wheel *w);
