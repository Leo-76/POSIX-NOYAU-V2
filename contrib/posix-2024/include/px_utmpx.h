/* <utmpx.h>; every function is prefixed with px_. */
#ifndef PX_UTMPX_H
#define PX_UTMPX_H

#include <utmpx.h>

void px_endutxent(void);
struct utmpx *px_getutxent(void);
struct utmpx *px_getutxid(const struct utmpx *key);
struct utmpx *px_getutxline(const struct utmpx *key);
struct utmpx *px_pututxline(const struct utmpx *u);
void px_setutxent(void);

#endif
