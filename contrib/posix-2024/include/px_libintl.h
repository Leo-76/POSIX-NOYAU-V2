/* <libintl.h>; every function is prefixed with px_. */
#ifndef PX_LIBINTL_H
#define PX_LIBINTL_H

#include <locale.h>

char *px_textdomain(const char *domain);
char *px_bindtextdomain(const char *domain, const char *dir);
char *px_bind_textdomain_codeset(const char *domain, const char *codeset);
char *px_dcgettext(const char *domain, const char *id, int category);
char *px_ngettext(const char *one, const char *many, unsigned long n);
char *px_dngettext(const char *domain, const char *one, const char *many, unsigned long n);
char *px_dcngettext(const char *domain, const char *one, const char *many, unsigned long n, int category);
char *px_dgettext_l(const char *domain, const char *id, locale_t loc);
char *px_dcgettext_l(const char *domain, const char *id, int category, locale_t loc);
char *px_ngettext_l(const char *one, const char *many, unsigned long n, locale_t loc);
char *px_dngettext_l(const char *domain, const char *one, const char *many, unsigned long n, locale_t loc);
char *px_dcngettext_l(const char *domain, const char *one, const char *many, unsigned long n, int category, locale_t loc);

char *px_gettext(const char *id);
char *px_dgettext(const char *domain, const char *id);
char *px_gettext_l(const char *id, locale_t loc);

#endif
