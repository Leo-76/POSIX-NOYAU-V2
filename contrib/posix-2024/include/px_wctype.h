/* <wctype.h>; every function is prefixed with px_. */
#ifndef PX_WCTYPE_H
#define PX_WCTYPE_H

#include <wctype.h>
#include <locale.h>

int px_iswalnum(wint_t wc);
int px_iswalnum_l(wint_t wc, locale_t loc);
int px_iswalpha(wint_t wc);
int px_iswalpha_l(wint_t wc, locale_t loc);
int px_iswblank(wint_t wc);
int px_iswblank_l(wint_t wc, locale_t loc);
int px_iswcntrl(wint_t wc);
int px_iswcntrl_l(wint_t wc, locale_t loc);
int px_iswctype(wint_t wc, wctype_t charclass);
int px_iswctype_l(wint_t wc, wctype_t charclass, locale_t loc);
int px_iswdigit(wint_t wc);
int px_iswdigit_l(wint_t wc, locale_t loc);
int px_iswgraph(wint_t wc);
int px_iswgraph_l(wint_t wc, locale_t loc);
int px_iswlower(wint_t wc);
int px_iswlower_l(wint_t wc, locale_t loc);
int px_iswprint(wint_t wc);
int px_iswprint_l(wint_t wc, locale_t loc);
int px_iswpunct(wint_t wc);
int px_iswpunct_l(wint_t wc, locale_t loc);
int px_iswspace(wint_t wc);
int px_iswspace_l(wint_t wc, locale_t loc);
int px_iswupper(wint_t wc);
int px_iswupper_l(wint_t wc, locale_t loc);
int px_iswxdigit(wint_t wc);
int px_iswxdigit_l(wint_t wc, locale_t loc);
wint_t px_towctrans(wint_t wc, wctrans_t desc);
wint_t px_towctrans_l(wint_t wc, wctrans_t desc, locale_t loc);
wint_t px_towlower(wint_t wc);
wint_t px_towlower_l(wint_t wc, locale_t loc);
wint_t px_towupper(wint_t wc);
wint_t px_towupper_l(wint_t wc, locale_t loc);
wctrans_t px_wctrans(const char *charclass);
wctrans_t px_wctrans_l(const char *charclass, locale_t loc);
wctype_t px_wctype(const char *property);
wctype_t px_wctype_l(const char *property, locale_t loc);

#endif
