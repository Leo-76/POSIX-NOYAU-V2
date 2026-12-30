/* <nl_types.h>; every function is prefixed with px_. */
#ifndef PX_NL_TYPES_H
#define PX_NL_TYPES_H

#include <nl_types.h>

nl_catd px_catopen(const char *name, int flag);
char *px_catgets(nl_catd catd, int set, int id, const char *fallback);
int px_catclose(nl_catd catd);

#endif
