/* Subset of <ctype.h>; every function is prefixed with px_. */
#ifndef PX_CTYPE_H
#define PX_CTYPE_H

#include <locale.h>

int px_isalnum(int c);
int px_isalnum_l(int c, locale_t loc);
int px_isalpha(int c);
int px_isalpha_l(int c, locale_t loc);
int px_isblank(int c);
int px_isblank_l(int c, locale_t loc);
int px_iscntrl(int c);
int px_iscntrl_l(int c, locale_t loc);
int px_isdigit(int c);
int px_isdigit_l(int c, locale_t loc);
int px_isgraph(int c);
int px_isgraph_l(int c, locale_t loc);
int px_islower(int c);
int px_islower_l(int c, locale_t loc);
int px_isprint(int c);
int px_isprint_l(int c, locale_t loc);
int px_ispunct(int c);
int px_ispunct_l(int c, locale_t loc);
int px_isspace(int c);
int px_isspace_l(int c, locale_t loc);
int px_isupper(int c);
int px_isupper_l(int c, locale_t loc);
int px_isxdigit(int c);
int px_isxdigit_l(int c, locale_t loc);
int px_tolower(int c);
int px_tolower_l(int c, locale_t loc);
int px_toupper(int c);
int px_toupper_l(int c, locale_t loc);

#endif
