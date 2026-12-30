#define _GNU_SOURCE
#include <errno.h>
#include <iconv.h>
#include <langinfo.h>
#include <locale.h>
#include <monetary.h>
#include <nl_types.h>
#include <stdint.h>
#include <time.h>
#include <unistd.h>
#include <wchar.h>
#include "p17.h"
P(setlocale) P(localeconv) P(nl_langinfo) P(newlocale) P(freelocale) P(uselocale) P(strfmon) P(wcsftime) P(catopen) P(catgets) P(catclose) P(iconv_open) P(iconv) P(iconv_close)
static uint64_t rnd(void) { static uint64_t x = 88172645463325252ULL; x ^= x << 13; x ^= x >> 7; x ^= x << 17; return x; }

int main(void) {
    setlocale(LC_ALL, "C.UTF-8");
    CHECK(p17_setlocale(LC_ALL, "") && p17_setlocale(LC_ALL, "POSIX") && !p17_setlocale(LC_ALL, "fr_FR"), "setlocale");
    CHECK(!strcmp(p17_localeconv()->decimal_point, "."), "localeconv");
    locale_t l = p17_newlocale(LC_ALL_MASK, "C", (locale_t)0);
    CHECK(l && p17_uselocale(l) == LC_GLOBAL_LOCALE && p17_uselocale((locale_t)0) == l && p17_uselocale(LC_GLOBAL_LOCALE) == l, "uselocale");
    p17_freelocale(l);
    nl_item items[] = {D_T_FMT, D_FMT, T_FMT, T_FMT_AMPM, AM_STR, PM_STR, DAY_1, DAY_7, ABDAY_3, MON_1, MON_12, ABMON_5, RADIXCHAR, THOUSEP, YESEXPR, NOEXPR, CODESET};
    for (size_t i = 0; i < sizeof items / sizeof *items; i++) CHECK(!strcmp(nl_langinfo(items[i]), p17_nl_langinfo(items[i])), "nl_langinfo %zu: %s / %s", i, nl_langinfo(items[i]), p17_nl_langinfo(items[i]));
    setlocale(LC_ALL, "C");
    const char *formats[] = {"%n", "%i", "[%10n]", "[%-10n]", "[%#5n]", "[%=*#6.3n]", "[%(n]", "[%.0n]", "%%", "[%+#4.1i]"};
    double values[] = {0, 1, -1, 1234.567, -1234.567, 0.005, 1e9, -42.5};
    for (size_t i = 0; i < 10; i++)
        for (size_t k = 0; k < 8; k++) {
            char a[100] = "", b[100] = "";
            ssize_t x = strfmon(a, sizeof a, formats[i], values[k]), y = p17_strfmon(b, sizeof b, formats[i], values[k]);
            CHECK(x == y && !strcmp(a, b), "strfmon %s %g: %zd [%s] / %zd [%s]", formats[i], values[k], x, a, y, b);
        }
    setlocale(LC_ALL, "C.UTF-8");
    time_t t = 1700000000;
    struct tm tm = *gmtime(&t);
    const wchar_t *wf[] = {L"%Y-%m-%d %H:%M:%S", L"\u00e9t\u00e9 %A %j", L"", L"%c|%x|%X"};
    for (int i = 0; i < 4; i++)
        for (size_t max = 1; max < 60; max += 7) {
            wchar_t a[64] = L"", b[64] = L"";
            size_t x = wcsftime(a, max, wf[i], &tm), y = p17_wcsftime(b, max, wf[i], &tm);
            CHECK(x == y && (!x || !wcscmp(a, b)), "wcsftime %d %zu: %zu %zu", i, max, x, y);
        }
    /* message catalogues through our gencat */
    FILE *f = fopen("build/test/m.msg", "w");
    fputs("$set 1\n$quote \"\n1 \"hello world\"\n2 \"tab\\there\"\n3 \"deleted\"\n$set 7\n5 \"long \\\nline\"\n", f);
    fclose(f);
    CHECK(!system("rm -f build/test/m.cat && make -s bin/gencat && bin/gencat build/test/m.cat build/test/m.msg"), "gencat");
    f = fopen("build/test/m2.msg", "w"); fputs("$set 1\n3\n4 added later\n", f); fclose(f);
    CHECK(!system("bin/gencat build/test/m.cat build/test/m2.msg"), "gencat merge");
    nl_catd c = p17_catopen("build/test/m.cat", 0);
    CHECK(c != (nl_catd)-1, "catopen");
    CHECK(!strcmp(p17_catgets(c, 1, 1, "?"), "hello world") && !strcmp(p17_catgets(c, 1, 2, "?"), "tab\there") && !strcmp(p17_catgets(c, 1, 3, "?"), "?") &&
          !strcmp(p17_catgets(c, 1, 4, "?"), "added later") && !strcmp(p17_catgets(c, 7, 5, "?"), "long line") && !strcmp(p17_catgets(c, 9, 9, "d"), "d"), "catgets");
    CHECK(!p17_catclose(c), "catclose");
    /* iconv: random input, small output buffers */
    const char *sets[] = {"UTF-8", "UTF-16", "UTF-16BE", "UTF-16LE", "UTF-32BE", "UTF-32LE", "ISO-8859-1", "ASCII"};
    for (int i = 0; i < 30000; i++) {
        const char *from = sets[rnd() % 8], *to = sets[rnd() % 8];
        char in[64], a[512], b[512];
        size_t len = rnd() % 40;
        if (i % 2) {                                      /* valid text in the source encoding */
            char u[64]; size_t n = 0;
            while (n + 4 < len) { uint32_t ch = rnd() % 3 == 0 ? rnd() % 0x110000 : rnd() % 300; if (ch >= 0xd800 && ch < 0xe000) continue;
                if (ch < 0x80) u[n++] = (char)ch; else if (ch < 0x800) u[n++] = (char)(0xc0 | ch >> 6), u[n++] = (char)(0x80 | (ch & 63));
                else if (ch < 0x10000) u[n++] = (char)(0xe0 | ch >> 12), u[n++] = (char)(0x80 | ((ch >> 6) & 63)), u[n++] = (char)(0x80 | (ch & 63));
                else u[n++] = (char)(0xf0 | ch >> 18), u[n++] = (char)(0x80 | ((ch >> 12) & 63)), u[n++] = (char)(0x80 | ((ch >> 6) & 63)), u[n++] = (char)(0x80 | (ch & 63)); }
            iconv_t h = iconv_open(from, "UTF-8"); char *p = u, *q = in; size_t l = n, m = sizeof in; iconv(h, &p, &l, &q, &m); iconv_close(h); len = sizeof in - m;
        } else for (size_t k = 0; k < len; k++) in[k] = (char)rnd();
        if (!(i % 2) && (!strcmp(from, "UTF-16") )) continue;         /* byte order without a mark is implementation-defined */
        /* bytes that can never start a UTF-8 sequence: the host reports some of them as merely incomplete */
        if (!(i % 2) && !strcmp(from, "UTF-8")) continue;
        iconv_t x = iconv_open(to, from), y = p17_iconv_open(to, from);
        size_t cap = rnd() % 200;
        if (!strcmp(to, "UTF-16") && cap < 6) cap += 6;   /* the host emits a byte order mark even when nothing else fits */
        char *p1 = in, *p2 = in, *o1 = a, *o2 = b;
        size_t l1 = len, l2 = len, m1 = cap, m2 = cap;
        errno = 0; size_t r1 = iconv(x, &p1, &l1, &o1, &m1); int e1 = errno;
        errno = 0; size_t r2 = p17_iconv(y, &p2, &l2, &o2, &m2); int e2 = errno;
        CHECK(r1 == r2 && (r1 != (size_t)-1 || e1 == e2) && l1 == l2 && m1 == m2 && !memcmp(a, b, cap - m1),
              "iconv %s -> %s len %zu cap %zu: %zd/%d left %zu out %zu vs %zd/%d left %zu out %zu", from, to, len, cap, (ssize_t)r1, e1, l1, cap - m1, (ssize_t)r2, e2, l2, cap - m2);
        iconv_close(x); p17_iconv_close(y);
    }
    DONE();
}
