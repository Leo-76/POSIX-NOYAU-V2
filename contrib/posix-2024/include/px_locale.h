/* <locale.h>; every function is prefixed with px_. */
#ifndef PX_LOCALE_H
#define PX_LOCALE_H

#include <locale.h>

locale_t px_duplocale(locale_t loc);
void px_freelocale(locale_t loc);
const char *px_getlocalename_l(int category, locale_t loc);
struct lconv *px_localeconv(void);
locale_t px_newlocale(int mask, const char *name, locale_t base);
char *px_setlocale(int category, const char *name);
locale_t px_uselocale(locale_t loc);

#endif
