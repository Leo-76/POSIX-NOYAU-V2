#ifndef PX_UTMPX_STATE_H
#define PX_UTMPX_STATE_H

#include <utmpx.h>

extern const char *px_utmpx_path;       /* may be changed before the first call */
extern int px_utmpx_fd;
int px_utmpx_matches(const struct utmpx *e, const struct utmpx *key);

#endif
