/* Wide strings and UTF-8 multibyte conversion (the locale encoding is always UTF-8). */
#include <errno.h>
#include <limits.h>
#include <locale.h>
#include <stdint.h>
#include <stdlib.h>
#include <wchar.h>
#include <wctype.h>

size_t wcslen(const wchar_t *s) { const wchar_t *p = s; while (*p) p++; return (size_t)(p - s); }
size_t wcsnlen(const wchar_t *s, size_t n) { size_t i = 0; while (i < n && s[i]) i++; return i; }
wchar_t *wmemcpy(wchar_t *restrict d, const wchar_t *restrict s, size_t n) { for (size_t i = 0; i < n; i++) d[i] = s[i]; return d; }
wchar_t *wmemmove(wchar_t *d, const wchar_t *s, size_t n) {
    if ((uintptr_t)d < (uintptr_t)s) for (size_t i = 0; i < n; i++) d[i] = s[i];
    else while (n--) d[n] = s[n];
    return d;
}
wchar_t *wmemset(wchar_t *d, wchar_t c, size_t n) { for (size_t i = 0; i < n; i++) d[i] = c; return d; }
int wmemcmp(const wchar_t *a, const wchar_t *b, size_t n) {
    for (; n; n--, a++, b++) if (*a != *b) return *a < *b ? -1 : 1;
    return 0;
}
wchar_t *wmemchr(const wchar_t *s, wchar_t c, size_t n) {
    for (; n; n--, s++) if (*s == c) return (wchar_t *)s;
    return NULL;
}
wchar_t *wcpcpy(wchar_t *restrict d, const wchar_t *restrict s) { while ((*d = *s++)) d++; return d; }
wchar_t *wcscpy(wchar_t *restrict d, const wchar_t *restrict s) { wcpcpy(d, s); return d; }
wchar_t *wcpncpy(wchar_t *restrict d, const wchar_t *restrict s, size_t n) {
    size_t len = wcsnlen(s, n);
    wmemcpy(d, s, len); wmemset(d + len, 0, n - len);
    return d + len;
}
wchar_t *wcsncpy(wchar_t *restrict d, const wchar_t *restrict s, size_t n) { wcpncpy(d, s, n); return d; }
wchar_t *wcscat(wchar_t *restrict d, const wchar_t *restrict s) { wcscpy(d + wcslen(d), s); return d; }
wchar_t *wcsncat(wchar_t *restrict d, const wchar_t *restrict s, size_t n) {
    wchar_t *p = d + wcslen(d); size_t len = wcsnlen(s, n);
    wmemcpy(p, s, len); p[len] = 0;
    return d;
}
int wcsncmp(const wchar_t *a, const wchar_t *b, size_t n) {
    for (; n; n--, a++, b++) if (*a != *b || !*a) return *a == *b ? 0 : *a < *b ? -1 : 1;
    return 0;
}
int wcscmp(const wchar_t *a, const wchar_t *b) { return wcsncmp(a, b, SIZE_MAX); }
int wcsncasecmp(const wchar_t *a, const wchar_t *b, size_t n) {
    for (; n; n--, a++, b++) {
        wint_t x = towlower((wint_t)*a), y = towlower((wint_t)*b);
        if (x != y || !x) return x == y ? 0 : x < y ? -1 : 1;
    }
    return 0;
}
int wcscasecmp(const wchar_t *a, const wchar_t *b) { return wcsncasecmp(a, b, SIZE_MAX); }
int wcscasecmp_l(const wchar_t *a, const wchar_t *b, locale_t l) { (void)l; return wcscasecmp(a, b); }
int wcsncasecmp_l(const wchar_t *a, const wchar_t *b, size_t n, locale_t l) { (void)l; return wcsncasecmp(a, b, n); }
int wcscoll(const wchar_t *a, const wchar_t *b) { return wcscmp(a, b); }
int wcscoll_l(const wchar_t *a, const wchar_t *b, locale_t l) { (void)l; return wcscmp(a, b); }
size_t wcsxfrm(wchar_t *restrict d, const wchar_t *restrict s, size_t n) {
    size_t len = wcslen(s);
    if (len < n) wcscpy(d, s);
    return len;
}
size_t wcsxfrm_l(wchar_t *restrict d, const wchar_t *restrict s, size_t n, locale_t l) { (void)l; return wcsxfrm(d, s, n); }
wchar_t *wcschr(const wchar_t *s, wchar_t c) {
    for (;; s++) { if (*s == c) return (wchar_t *)s; if (!*s) return NULL; }
}
wchar_t *wcsrchr(const wchar_t *s, wchar_t c) {
    const wchar_t *r = NULL;
    do if (*s == c) r = s; while (*s++);
    return (wchar_t *)r;
}
size_t wcsspn(const wchar_t *s, const wchar_t *set) { size_t i = 0; while (s[i] && wcschr(set, s[i])) i++; return i; }
size_t wcscspn(const wchar_t *s, const wchar_t *set) { size_t i = 0; while (s[i] && !wcschr(set, s[i])) i++; return i; }
wchar_t *wcspbrk(const wchar_t *s, const wchar_t *set) { s += wcscspn(s, set); return *s ? (wchar_t *)s : NULL; }
wchar_t *wcsstr(const wchar_t *h, const wchar_t *n) {
    size_t len = wcslen(n);
    if (!len) return (wchar_t *)h;
    for (; *h; h++) if (!wcsncmp(h, n, len)) return (wchar_t *)h;
    return NULL;
}
wchar_t *wcstok(wchar_t *restrict s, const wchar_t *restrict sep, wchar_t **restrict save) {
    if (!s && !(s = *save)) return NULL;
    s += wcsspn(s, sep);
    if (!*s) { *save = NULL; return NULL; }
    wchar_t *e = s + wcscspn(s, sep);
    if (*e) { *e = 0; *save = e + 1; } else *save = NULL;
    return s;
}
wchar_t *wcsdup(const wchar_t *s) {
    size_t n = wcslen(s) + 1;
    wchar_t *d = malloc(n * sizeof *d);
    return d ? wmemcpy(d, s, n) : NULL;
}
int wcwidth(wchar_t c) {
    if (!c) return 0;
    if (c < 32 || (c >= 127 && c < 160)) return -1;
    if (c >= 0x300 && c <= 0x36f) return 0;
    if ((c >= 0x1100 && c <= 0x115f) || (c >= 0x2e80 && c <= 0xa4cf) || (c >= 0xac00 && c <= 0xd7a3) ||
        (c >= 0xf900 && c <= 0xfaff) || (c >= 0xff00 && c <= 0xff60) || (c >= 0x20000 && c <= 0x3fffd)) return 2;
    return 1;
}
int wcswidth(const wchar_t *s, size_t n) {
    int w = 0;
    for (; n && *s; n--, s++) { int c = wcwidth(*s); if (c < 0) return -1; w += c; }
    return w;
}

/* mbstate_t holds: __count = bytes still expected, __value.__wch = partial code point. */
int mbsinit(const mbstate_t *st) { return !st || !st->__count; }
size_t mbrtowc(wchar_t *restrict pwc, const char *restrict s, size_t n, mbstate_t *restrict st) {
    static mbstate_t internal;
    if (!st) st = &internal;
    if (!s) { s = ""; n = 1; pwc = NULL; }
    for (size_t i = 0; i < n; i++) {
        unsigned char b = (unsigned char)s[i];
        unsigned cp; int left;
        if (!st->__count) {
            if (b < 0x80) { if (pwc) *pwc = b; return b ? i + 1 : 0; }
            if (b >= 0xc2 && b <= 0xdf) { cp = b & 31; left = 1; }
            else if ((b & 0xf0) == 0xe0) { cp = b & 15; left = 2; }
            else if (b >= 0xf0 && b <= 0xf4) { cp = b & 7; left = 3; }
            else goto bad;
            /* remember the total length in the high byte to reject overlong forms */
            st->__count = left; st->__value.__wch = cp | (unsigned)left << 24;
            continue;
        }
        if ((b & 0xc0) != 0x80) goto bad;
        unsigned v = st->__value.__wch, total = v >> 24;
        cp = ((v & 0xffffff) << 6) | (b & 63);
        if (--st->__count) { st->__value.__wch = cp | total << 24; continue; }
        if ((total == 2 && cp < 0x800) || (total == 3 && cp < 0x10000) || (cp >= 0xd800 && cp < 0xe000) || cp > 0x10ffff) goto bad;
        if (pwc) *pwc = (wchar_t)cp;
        return i + 1;
    }
    return (size_t)-2;
bad:
    st->__count = 0; errno = EILSEQ;
    return (size_t)-1;
}
size_t mbrlen(const char *restrict s, size_t n, mbstate_t *restrict st) {
    static mbstate_t internal;
    return mbrtowc(NULL, s, n, st ? st : &internal);
}
size_t wcrtomb(char *restrict s, wchar_t wc, mbstate_t *restrict st) {
    (void)st;
    char tmp[4];
    if (!s) { s = tmp; wc = 0; }
    unsigned c = (unsigned)wc;
    if (c < 0x80) { s[0] = (char)c; return 1; }
    if (c < 0x800) { s[0] = (char)(0xc0 | c >> 6); s[1] = (char)(0x80 | (c & 63)); return 2; }
    if (c >= 0xd800 && c < 0xe000) goto bad;
    if (c < 0x10000) { s[0] = (char)(0xe0 | c >> 12); s[1] = (char)(0x80 | (c >> 6 & 63)); s[2] = (char)(0x80 | (c & 63)); return 3; }
    if (c > 0x10ffff) goto bad;
    s[0] = (char)(0xf0 | c >> 18); s[1] = (char)(0x80 | (c >> 12 & 63)); s[2] = (char)(0x80 | (c >> 6 & 63)); s[3] = (char)(0x80 | (c & 63));
    return 4;
bad:
    errno = EILSEQ;
    return (size_t)-1;
}
wint_t btowc(int c) { return c >= 0 && c < 128 ? (wint_t)c : WEOF; }
int wctob(wint_t c) { return c < 128 ? (int)c : -1; }
int mbtowc(wchar_t *restrict pwc, const char *restrict s, size_t n) {
    if (!s) return 0;
    mbstate_t st = {0};
    size_t r = mbrtowc(pwc, s, n, &st);
    if (r >= (size_t)-2) { errno = EILSEQ; return -1; }
    return (int)r;
}
int mblen(const char *s, size_t n) { return mbtowc(NULL, s, n); }
int wctomb(char *s, wchar_t wc) { return s ? (int)wcrtomb(s, wc, NULL) : 0; }
size_t mbsnrtowcs(wchar_t *restrict d, const char **restrict src, size_t nms, size_t len, mbstate_t *restrict st) {
    static mbstate_t internal;
    if (!st) st = &internal;
    const char *s = *src; size_t n = 0;
    while ((!d || n < len) && nms) {
        wchar_t wc;
        size_t r = mbrtowc(&wc, s, nms, st);
        if (r == (size_t)-1) { if (d) *src = s; return r; }
        if (r == (size_t)-2) { s += nms; break; }
        if (d) d[n] = wc;
        if (!r) { if (d) *src = NULL; return n; }
        s += r; nms -= r; n++;
    }
    if (d) *src = s;
    return n;
}
size_t mbsrtowcs(wchar_t *restrict d, const char **restrict src, size_t len, mbstate_t *restrict st) {
    return mbsnrtowcs(d, src, SIZE_MAX, len, st);
}
size_t wcsnrtombs(char *restrict d, const wchar_t **restrict src, size_t nwc, size_t len, mbstate_t *restrict st) {
    const wchar_t *s = *src; size_t n = 0;
    while (nwc) {
        char buf[4];
        size_t r = wcrtomb(buf, *s, st);
        if (r == (size_t)-1) { if (d) *src = s; return r; }
        if (d) { if (n + r > len) break; for (size_t i = 0; i < r; i++) d[n + i] = buf[i]; }
        if (!*s) { if (d) *src = NULL; return n; }
        n += r; s++; nwc--;
    }
    if (d) *src = s;
    return n;
}
size_t wcsrtombs(char *restrict d, const wchar_t **restrict src, size_t len, mbstate_t *restrict st) {
    return wcsnrtombs(d, src, SIZE_MAX, len, st);
}
size_t mbstowcs(wchar_t *restrict d, const char *restrict s, size_t n) { mbstate_t st = {0}; return mbsrtowcs(d, &s, n, &st); }
size_t wcstombs(char *restrict d, const wchar_t *restrict s, size_t n) { mbstate_t st = {0}; return wcsrtombs(d, &s, n, &st); }
