/* <wctype.h> and <wchar.h>, compared with libc in the C locale (ASCII data). */
#include "px_wchar.h"
#include "px_wctype.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static long checks, failures;

#define CHECK(cond) do { \
    checks++; \
    if (!(cond) && failures++ < 20) \
        printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
} while (0)

static int sign(int v) { return (v > 0) - (v < 0); }

static void random_wide(wchar_t *s, int max)
{
    static const wchar_t set[] = L"aAbBc ,;x019+-.e";
    int n = rand() % max;

    for (int i = 0; i < n; i++)
        s[i] = set[rand() % (sizeof set / sizeof *set - 1)];
    s[n] = 0;
}

#define SAME_PTR(a_, b_) do { \
    const wchar_t *m_ = (a_), *t_ = (b_); \
    CHECK(m_ == t_); \
} while (0)

#define BOTH(mine, theirs) do { \
    for (int k_ = 0; k_ < 100; k_++) x[k_] = y[k_] = L'#'; \
    wcscpy(x, b); wcscpy(y, b); \
    mine; theirs; \
    CHECK(memcmp(x, y, sizeof x) == 0); \
} while (0)

int main(void)
{
    static const char *const classes[] = {"alnum", "alpha", "blank", "cntrl", "digit", "graph",
                                          "lower", "print", "punct", "space", "upper", "xdigit", "no"};
    srand(24);
    for (wint_t c = 0; c < 128; c++) {
        for (int i = 0; i < 13; i++)
            CHECK(!px_iswctype(c, px_wctype(classes[i])) == !iswctype(c, wctype(classes[i])));
        CHECK(px_towlower(c) == towlower(c) && px_towupper(c) == towupper(c));
        CHECK(px_towctrans(c, px_wctrans("toupper")) == towupper(c));
        CHECK(px_towctrans(c, px_wctrans("tolower")) == towlower(c));
    }
    CHECK(px_wctrans("nothing") == 0);

    for (int it = 0; it < 20000; it++) {
        wchar_t a[40], b[40], x[100], y[100];
        size_t n = (size_t)(rand() % 30);
        wchar_t c = L"abc ,\0"[rand() % 6];

        random_wide(a, 30);
        random_wide(b, rand() % 2 ? 4 : 30);
        CHECK(px_wcslen(a) == wcslen(a) && px_wcsnlen(a, n) == wcsnlen(a, n));
        CHECK(sign(px_wcscmp(a, b)) == sign(wcscmp(a, b)));
        CHECK(sign(px_wcsncmp(a, b, n)) == sign(wcsncmp(a, b, n)));
        CHECK(sign(px_wcscasecmp(a, b)) == sign(wcscasecmp(a, b)));
        CHECK(sign(px_wcsncasecmp(a, b, n)) == sign(wcsncasecmp(a, b, n)));
        SAME_PTR(px_wcschr(a, c), wcschr(a, c));
        SAME_PTR(px_wcsrchr(a, c), wcsrchr(a, c));
        SAME_PTR(px_wcsstr(a, b), wcsstr(a, b));
        SAME_PTR(px_wcspbrk(a, b), wcspbrk(a, b));
        SAME_PTR(px_wmemchr(a, c, n), wmemchr(a, c, n));
        CHECK(px_wcsspn(a, b) == wcsspn(a, b) && px_wcscspn(a, b) == wcscspn(a, b));
        BOTH(px_wcscpy(x, a), wcscpy(y, a));
        BOTH(px_wcsncpy(x, a, n), wcsncpy(y, a, n));
        BOTH(px_wcpncpy(x, a, n), wcpncpy(y, a, n));
        BOTH(px_wcscat(x, a), wcscat(y, a));
        BOTH(px_wcsncat(x, a, n), wcsncat(y, a, n));
        BOTH(px_wcslcpy(x, a, n), wcslcpy(y, a, n));
        BOTH(px_wcslcat(x, a, n), wcslcat(y, a, n));
        BOTH(px_wmemcpy(x, a, n), wmemcpy(y, a, n));
        BOTH(px_wmemset(x, c, n), wmemset(y, c, n));
        BOTH(px_wmemmove(x + 3, x, n), wmemmove(y + 3, y, n));

        wchar_t *s1, *s2, *p, *q;
        wcscpy(x, a); wcscpy(y, a);
        p = px_wcstok(x, b, &s1); q = wcstok(y, b, &s2);
        while (p && q) {
            CHECK(p - x == q - y && wcscmp(p, q) == 0);
            p = px_wcstok(NULL, b, &s1); q = wcstok(NULL, b, &s2);
        }
        CHECK(p == NULL && q == NULL);

        wchar_t *e1, *e2;
        CHECK(px_wcstol(a, &e1, 10) == wcstol(a, &e2, 10) && e1 == e2);
        CHECK(px_wcstod(a, &e1) == wcstod(a, &e2) && e1 == e2);

        char m[64], t[64];
        const wchar_t *w1 = a, *w2 = a;
        mbstate_t st = {0};
        CHECK(px_wcsrtombs(m, &w1, n, &st) == wcsrtombs(t, &w2, n, &st) && w1 == w2);
        const char *n1 = m, *n2 = m;
        m[n < 60 ? n : 60] = '\0';
        wchar_t o1[64], o2[64];
        CHECK(px_mbsrtowcs(o1, &n1, 63, &st) == mbsrtowcs(o2, &n2, 63, &st) && n1 == n2);
    }
    CHECK(px_btowc('a') == L'a' && px_wctob(L'a') == 'a' && px_wctob(300) == EOF);
    printf("%ld checks, %ld failures\n", checks, failures);
    return failures != 0;
}
