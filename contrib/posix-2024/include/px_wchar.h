/* <wchar.h>; every function is prefixed with px_. */
#ifndef PX_WCHAR_H
#define PX_WCHAR_H

#include <wchar.h>
#include <time.h>
#include <locale.h>
#include <stdint.h>

wint_t px_btowc(int c);
size_t px_mbrlen(const char *restrict s, size_t n, mbstate_t *restrict state);
size_t px_mbrtowc(wchar_t *restrict out, const char *restrict s, size_t n, mbstate_t *restrict state);
int px_mbsinit(const mbstate_t *state);
size_t px_mbsnrtowcs(wchar_t *restrict dst, const char **restrict src, size_t nms, size_t len, mbstate_t *restrict state);
size_t px_mbsrtowcs(wchar_t *restrict dst, const char **restrict src, size_t len, mbstate_t *restrict state);
wchar_t *px_wcpcpy(wchar_t *restrict dst, const wchar_t *restrict src);
wchar_t *px_wcpncpy(wchar_t *restrict dst, const wchar_t *restrict src, size_t n);
size_t px_wcrtomb(char *restrict s, wchar_t wc, mbstate_t *restrict state);
int px_wcscasecmp(const wchar_t *a, const wchar_t *b);
int px_wcscasecmp_l(const wchar_t *a, const wchar_t *b, locale_t loc);
wchar_t *px_wcscat(wchar_t *restrict dst, const wchar_t *restrict src);
wchar_t *px_wcschr(const wchar_t *s, wchar_t c);
int px_wcscmp(const wchar_t *a, const wchar_t *b);
int px_wcscoll(const wchar_t *a, const wchar_t *b);
int px_wcscoll_l(const wchar_t *a, const wchar_t *b, locale_t loc);
wchar_t *px_wcscpy(wchar_t *restrict dst, const wchar_t *restrict src);
size_t px_wcscspn(const wchar_t *s, const wchar_t *reject);
wchar_t *px_wcsdup(const wchar_t *s);
size_t px_wcslcat(wchar_t *restrict dst, const wchar_t *restrict src, size_t size);
size_t px_wcslcpy(wchar_t *restrict dst, const wchar_t *restrict src, size_t size);
size_t px_wcslen(const wchar_t *s);
int px_wcsncasecmp(const wchar_t *a, const wchar_t *b, size_t n);
int px_wcsncasecmp_l(const wchar_t *a, const wchar_t *b, size_t n, locale_t loc);
wchar_t *px_wcsncat(wchar_t *restrict dst, const wchar_t *restrict src, size_t n);
int px_wcsncmp(const wchar_t *a, const wchar_t *b, size_t n);
wchar_t *px_wcsncpy(wchar_t *restrict dst, const wchar_t *restrict src, size_t n);
size_t px_wcsnlen(const wchar_t *s, size_t max);
size_t px_wcsnrtombs(char *restrict dst, const wchar_t **restrict src, size_t nwc, size_t len, mbstate_t *restrict state);
wchar_t *px_wcspbrk(const wchar_t *s, const wchar_t *accept);
wchar_t *px_wcsrchr(const wchar_t *s, wchar_t c);
size_t px_wcsrtombs(char *restrict dst, const wchar_t **restrict src, size_t len, mbstate_t *restrict state);
size_t px_wcsspn(const wchar_t *s, const wchar_t *accept);
wchar_t *px_wcsstr(const wchar_t *restrict hay, const wchar_t *restrict needle);
double px_wcstod(const wchar_t *restrict s, wchar_t **restrict end);
float px_wcstof(const wchar_t *restrict s, wchar_t **restrict end);
intmax_t px_wcstoimax(const wchar_t *restrict s, wchar_t **restrict end, int base);
wchar_t *px_wcstok(wchar_t *restrict s, const wchar_t *restrict sep, wchar_t **restrict state);
long px_wcstol(const wchar_t *restrict s, wchar_t **restrict end, int base);
long double px_wcstold(const wchar_t *restrict s, wchar_t **restrict end);
long long px_wcstoll(const wchar_t *restrict s, wchar_t **restrict end, int base);
unsigned long px_wcstoul(const wchar_t *restrict s, wchar_t **restrict end, int base);
unsigned long long px_wcstoull(const wchar_t *restrict s, wchar_t **restrict end, int base);
uintmax_t px_wcstoumax(const wchar_t *restrict s, wchar_t **restrict end, int base);
size_t px_wcsxfrm(wchar_t *restrict dst, const wchar_t *restrict src, size_t n);
size_t px_wcsxfrm_l(wchar_t *restrict dst, const wchar_t *restrict src, size_t n, locale_t loc);
int px_wctob(wint_t wc);
wchar_t *px_wmemchr(const wchar_t *s, wchar_t c, size_t n);
int px_wmemcmp(const wchar_t *a, const wchar_t *b, size_t n);
wchar_t *px_wmemcpy(wchar_t *restrict dst, const wchar_t *restrict src, size_t n);
wchar_t *px_wmemmove(wchar_t *dst, const wchar_t *src, size_t n);
wchar_t *px_wmemset(wchar_t *s, wchar_t c, size_t n);

int px_wcwidth(wchar_t wc);
int px_wcswidth(const wchar_t *s, size_t n);
size_t px_wcsftime(wchar_t *restrict s, size_t max, const wchar_t *restrict format, const struct tm *restrict tm);

#endif
