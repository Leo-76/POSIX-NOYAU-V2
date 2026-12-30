/* <langinfo.h>; every function is prefixed with px_. */
#ifndef PX_LANGINFO_H
#define PX_LANGINFO_H

#include <langinfo.h>
#include <locale.h>

char *px_nl_langinfo(nl_item item);
char *px_nl_langinfo_l(nl_item item, locale_t loc);

#endif
