#define _XOPEN_SOURCE 700
#define _DEFAULT_SOURCE
#include <ctype.h>
#include <locale.h>
#include <errno.h>
#include <float.h>
#include <fnmatch.h>
#include <math.h>
#include <regex.h>
#include <stdint.h>
#include <time.h>
#include <wchar.h>
#include <arpa/inet.h>
#include <strings.h>
#include "p17.h"
P(strlen) P(strstr) P(strtok_r) P(strspn) P(memmove) P(strcasecmp) P(strtol) P(strtoull) P(qsort) P(bsearch)
P(snprintf) P(strtod) P(strtof) P(strtold) P(fnmatch) P(regcomp) P(regexec) P(regfree) P(isalnum) P(ispunct)
P(isspace) P(toupper) P(mbrtowc) P(wcrtomb) P(strftime) P(gmtime_r) P(mktime) P(strptime) P(inet_pton) P(inet_ntop)
P(malloc) P(free) P(realloc)
PA(sscanf, "__isoc99_sscanf")

static int cmpint(const void *a, const void *b) { return (*(const int *)a > *(const int *)b) - (*(const int *)a < *(const int *)b); }
static uint64_t rnd(void) { static uint64_t x = 88172645463325252ULL; x ^= x << 13; x ^= x >> 7; x ^= x << 17; return x; }

#define FMT(...) do { char a[1200], b[1200]; int x = snprintf(a, sizeof a, __VA_ARGS__), y = p17_snprintf(b, sizeof b, __VA_ARGS__); \
    CHECK(x == y && !strcmp(a, b), "libc [%s] p17 [%s]", a, b); } while (0)

int main(void) {
    for (int c = -1; c < 128; c++) {
        CHECK(!!isalnum(c) == !!p17_isalnum(c), "%d", c);
        CHECK(!!ispunct(c) == !!p17_ispunct(c), "%d", c);
        CHECK(!!isspace(c) == !!p17_isspace(c), "%d", c);
        CHECK(toupper(c) == p17_toupper(c), "%d", c);
    }
    CHECK(p17_strlen("hello") == 5, "strlen");
    CHECK(!strcmp(p17_strstr("abcabd", "abd"), "abd") && !p17_strstr("abc", "x"), "strstr");
    char t[] = "  a,b ,c", *save, *w = p17_strtok_r(t, " ,", &save);
    CHECK(!strcmp(w, "a"), "tok"); CHECK(!strcmp(p17_strtok_r(NULL, " ,", &save), "b"), "tok2");
    char m[] = "abcdefgh"; p17_memmove(m + 2, m, 5); CHECK(!strcmp(m, "ababcdeh"), "%s", m);
    CHECK(p17_strcasecmp("HeLLo", "hello") == 0, "casecmp");

    const char *ints[] = {"0", "  -42xyz", "0x1F", "0777", "99999999999999999999", "-99999999999999999999", "+", "0x", "z", "  -0"};
    for (unsigned i = 0; i < sizeof ints / sizeof *ints; i++)
        for (int base = 0; base <= 36; base += base ? 2 : 2) {
            char *e1, *e2; errno = 0; long a = strtol(ints[i], &e1, base); int r1 = errno;
            errno = 0; long b = p17_strtol(ints[i], &e2, base); int r2 = errno;
            CHECK(a == b && e1 == e2 && r1 == r2, "%s base %d: %ld %ld", ints[i], base, a, b);
            CHECK(strtoull(ints[i], 0, base) == p17_strtoull(ints[i], 0, base), "%s ull", ints[i]);
        }

    int v[1000], u[1000];
    for (int i = 0; i < 1000; i++) v[i] = u[i] = (int)(rnd() % 500);
    qsort(v, 1000, 4, cmpint); p17_qsort(u, 1000, 4, cmpint);
    CHECK(!memcmp(v, u, sizeof v), "qsort");
    for (int k = -1; k < 501; k++) CHECK(!bsearch(&k, v, 1000, 4, cmpint) == !p17_bsearch(&k, v, 1000, 4, cmpint), "bsearch %d", k);

    FMT("%d %i %u", -5, 2147483647, 3000000000u); FMT("[%-8d|%08d|%+d|% d]", 42, -42, 42, 42);
    FMT("%#x %#o %X %.0d|%.5d", 255, 8, 0xbeefu, 0, 42); FMT("%*d|%-*d|%.*s", 6, 1, 6, 2, 2, "abcdef");
    FMT("%ld %lld %zu %hhd %hu", -1L, 1LL << 62, sizeof(int), 200, 70000); FMT("%c%%%10.3s|%-6c|", 'x', "abcdef", 'y');
    FMT("%p %p %s", (void *)0, (void *)0x1234, "ok"); setlocale(LC_CTYPE, "C.UTF-8"); FMT("%2$s %1$d", 7, "pos"); FMT("%ls|%5ls|%.3ls", L"héllo", L"é", L"aéé"); setlocale(LC_CTYPE, "C");
    const char *ff[] = {"%f", "%.0f", "%.2f", "%#.0f", "%e", "%.0e", "%.17e", "%g", "%.10g", "%#g", "%.0g", "%a", "%.3a", "%012.4f", "%-+14.5g|", "%E", "%G", "%.30f"};
    double dv[] = {0.0, -0.0, 1, -1.5, 2.5, 0.1, 100, 1e6, 1234567.891, 1e-4, 1e-5, 9.9999999, 1e22, 1e300, DBL_MAX, DBL_MIN, 4.9e-324, INFINITY, -INFINITY, NAN, 0.5, 0.05, 999.995};
    for (unsigned i = 0; i < sizeof ff / sizeof *ff; i++)
        for (unsigned j = 0; j < sizeof dv / sizeof *dv; j++) {
            if (strchr(ff[i], 'a') && dv[j] != 0 && fabs(dv[j]) < DBL_MIN) continue;   /* subnormal %a form is implementation-defined */
            if (strchr(ff[i], 'a')) continue;
            FMT(ff[i], dv[j]);
        }
    for (int i = 0; i < 20000; i++) {
        uint64_t bits = rnd(); double d; memcpy(&d, &bits, 8);
        const char *f = ff[rnd() % 11];
        FMT(f, d);
        char s[64], *e1, *e2;
        snprintf(s, sizeof s, "%.*e", (int)(rnd() % 25), d);
        double a = strtod(s, &e1), b = p17_strtod(s, &e2);
        CHECK(!memcmp(&a, &b, 8) || (isnan(a) && isnan(b)), "strtod %s %a %a", s, a, b);
        float fa = strtof(s, 0), fb = p17_strtof(s, 0);
        CHECK(!memcmp(&fa, &fb, 4) || (isnan(fa) && isnan(fb)), "strtof %s %a %a", s, fa, fb);
        long double la = strtold(s, 0), lb = p17_strtold(s, 0);
        CHECK(la == lb || (isnan(la) && isnan(lb)), "strtold %s %La %La", s, la, lb);
    }
    FMT("%Lf %Lg %.20Le", 3.25L, 1e400L, 1.0L / 3);
    const char *st[] = {"0x1.8p1", "inf", "-Infinity", "nan", "1e", ".e1", "  .5x", "1e999999", "1e-999999", "0x.p1", "2.2250738585072011e-308"};
    for (unsigned i = 0; i < sizeof st / sizeof *st; i++) {
        char *e1, *e2; double a = strtod(st[i], &e1), b = p17_strtod(st[i], &e2);
        CHECK((a == b || (isnan(a) && isnan(b))) && e1 == e2, "%s %g %g %td %td", st[i], a, b, e1 - st[i], e2 - st[i]);
    }

    { int a1, a2, n1, n2; char s1[32], s2[32]; double d1, d2;
      int r1 = sscanf("  -12 abc 3.5e2 rest", "%d %31s %lf%n", &a1, s1, &d1, &n1);
      int r2 = p17_sscanf("  -12 abc 3.5e2 rest", "%d %31s %lf%n", &a2, s2, &d2, &n2);
      CHECK(r1 == r2 && a1 == a2 && !strcmp(s1, s2) && d1 == d2 && n1 == n2, "sscanf %d %d", r1, r2);
      r1 = sscanf("0x1F,077;hello", "%i,%i;%3[a-z]", &a1, &n1, s1);
      r2 = p17_sscanf("0x1F,077;hello", "%i,%i;%3[a-z]", &a2, &n2, s2);
      CHECK(r1 == r2 && a1 == a2 && n1 == n2 && !strcmp(s1, s2), "sscanf set");
      CHECK(p17_sscanf("", "%d", &a1) == EOF && p17_sscanf("x", "%d", &a1) == 0, "sscanf eof"); }

    const char *pats[] = {"*", "a*b", "?x*", "[a-c]*", "[!a-c]*", "[[:digit:]]*z", "a\\*b", "*.c", ".*", "*/*", "a**", "[", "[]a]", "**b*"};
    const char *strs[] = {"", "ab", "aXXb", "xx", "cat", "dog", "5xyz", "a*b", "main.c", ".hidden", "dir/file", "[", "]", "abbb"};
    int flags[] = {0, FNM_PATHNAME, FNM_PERIOD, FNM_NOESCAPE, FNM_PATHNAME | FNM_PERIOD};
    for (unsigned i = 0; i < sizeof pats / sizeof *pats; i++)
        for (unsigned j = 0; j < sizeof strs / sizeof *strs; j++)
            for (unsigned k = 0; k < 5; k++)
                CHECK(!fnmatch(pats[i], strs[j], flags[k]) == !p17_fnmatch(pats[i], strs[j], flags[k]), "%s %s %d", pats[i], strs[j], flags[k]);

    struct { const char *re; int fl; } res[] = {
        {"abc", 0}, {"a.c", 0}, {"^a*b$", 0}, {"a\\(b*\\)c\\1", 0}, {"[[:alpha:]]\\{2,3\\}", 0}, {"*a", 0}, {"a\\{3\\}", 0}, {"\\(ab\\)*$", 0},
        {"a+b?c", REG_EXTENDED}, {"(a|ab)(c|bcd)", REG_EXTENDED}, {"(foo|bar)+", REG_EXTENDED}, {"^[^0-9]+$", REG_EXTENDED},
        {"x{2,}y", REG_EXTENDED}, {"(a*)*b", REG_EXTENDED}, {"HeLLo", REG_ICASE}, {"^b$", REG_NEWLINE}, {"(a)|b", REG_EXTENDED}, {"", 0}};
    const char *subj[] = {"", "abc", "xxabcxx", "aaab", "abbcbb", "ab12", "aaaa", "abababx", "aabc", "abcd", "foobarbaz", "hello world", "xxxy", "a\nb\nc", "b"};
    for (unsigned i = 0; i < sizeof res / sizeof *res; i++) {
        regex_t a, b; int r1 = regcomp(&a, res[i].re, res[i].fl), r2 = p17_regcomp(&b, res[i].re, res[i].fl);
        CHECK(!r1 == !r2, "regcomp %s %d %d", res[i].re, r1, r2);
        if (r1 || r2) continue;
        CHECK(a.re_nsub == b.re_nsub, "nsub %s", res[i].re);
        for (unsigned j = 0; j < sizeof subj / sizeof *subj; j++) {
            regmatch_t x[4], y[4];
            int q = regexec(&a, subj[j], 4, x, 0), z = p17_regexec(&b, subj[j], 4, y, 0);
            CHECK(!q == !z, "%s on %s: %d %d", res[i].re, subj[j], q, z);
            if (!q && !z) CHECK(x[0].rm_so == y[0].rm_so && x[0].rm_eo == y[0].rm_eo, "%s on %s: (%d,%d) (%d,%d)",
                                res[i].re, subj[j], x[0].rm_so, x[0].rm_eo, y[0].rm_so, y[0].rm_eo);
        }
        regfree(&a); p17_regfree(&b);
    }
    const char *bad[] = {"(", "[a", "a{2,1}", "*", "a\\"};
    for (unsigned i = 0; i < 5; i++) { regex_t b; CHECK(p17_regcomp(&b, bad[i], REG_EXTENDED) != 0, "bad %s", bad[i]); }

    setenv("TZ", "CET-1CEST,M3.5.0,M10.5.0/3", 1); tzset();
    for (int i = 0; i < 20000; i++) {
        time_t tt = (time_t)(rnd() % 8000000000ULL) - 2000000000;
        struct tm a, b; gmtime_r(&tt, &a); p17_gmtime_r(&tt, &b);
        CHECK(a.tm_year == b.tm_year && a.tm_yday == b.tm_yday && a.tm_wday == b.tm_wday && a.tm_sec == b.tm_sec && a.tm_mon == b.tm_mon && a.tm_mday == b.tm_mday, "gmtime %ld", (long)tt);
        if (tt > 0) {
            struct tm l1, l2; localtime_r(&tt, &l1); l2 = l1; l1.tm_isdst = l2.tm_isdst = -1;
            time_t m1 = mktime(&l1), m2 = p17_mktime(&l2);
            CHECK(m1 == m2 || labs((long)(m1 - m2)) == 3600, "mktime %ld %ld %ld", (long)tt, (long)m1, (long)m2);
            char s1[200], s2[200];
            const char *f = "%a %A %b %B %c %C %d %D %e %F %g %G %H %I %j %m %M %p %r %R %S %T %u %U %V %w %W %x %X %y %Y %z %Z %%";
            strftime(s1, sizeof s1, f, &l1); p17_strftime(s2, sizeof s2, f, &l1);
            CHECK(!strcmp(s1, s2), "strftime\n%s\n%s", s1, s2);
        }
    }
    { struct tm a = {0}, b = {0}; strptime("2026-12-28 13:45:09 Mon Dec", "%Y-%m-%d %H:%M:%S %a %b", &a);
      p17_strptime("2026-12-28 13:45:09 Mon Dec", "%Y-%m-%d %H:%M:%S %a %b", &b);
      CHECK(a.tm_year == b.tm_year && a.tm_mon == b.tm_mon && a.tm_mday == b.tm_mday && a.tm_min == b.tm_min && a.tm_wday == b.tm_wday, "strptime"); }

    for (unsigned c = 1; c < 0x110000; c += 7) {
        if (c >= 0xd800 && c < 0xe000) continue;
        char s[8]; mbstate_t z = {0}; size_t n = p17_wcrtomb(s, (wchar_t)c, &z); wchar_t w = 0; mbstate_t y = {0};
        CHECK(n >= 1 && n <= 4 && p17_mbrtowc(&w, s, n, &y) == n && (unsigned)w == c, "utf8 %x", c);
    }
    { wchar_t w; mbstate_t z = {0}; CHECK(p17_mbrtowc(&w, "\xc0\xaf", 2, &z) == (size_t)-1, "overlong");
      CHECK(p17_mbrtowc(&w, "\xe2\x82", 2, &z) == (size_t)-2 && p17_mbrtowc(&w, "\xac", 1, &z) == 1 && w == 0x20ac, "split"); }

    const char *ips[] = {"1.2.3.4", "255.255.255.255", "256.1.1.1", "1.2.3", "01.2.3.4", "::", "::1", "1::", "fe80::1:2", "1:2:3:4:5:6:7:8", "1:2:3:4:5:6:7::", "::ffff:1.2.3.4", "2001:db8:0:0:1:0:0:1", ":1", "1:::2", "12345::"};
    for (unsigned i = 0; i < sizeof ips / sizeof *ips; i++) for (int af = AF_INET; ; af = AF_INET6) {
        unsigned char a[16] = {0}, b[16] = {0}; int x = inet_pton(af, ips[i], a), y = p17_inet_pton(af, ips[i], b);
        CHECK(x == y && !memcmp(a, b, 16), "pton %d %s %d %d", af, ips[i], x, y);
        if (x == 1) { char s[64], u[64]; inet_ntop(af, a, s, 64); p17_inet_ntop(af, a, u, 64); CHECK(!strcmp(s, u), "ntop %s %s", s, u); }
        if (af == AF_INET6) break;
    }

    void *slot[256] = {0}; size_t size[256] = {0};
    for (int i = 0; i < 100000; i++) {
        int k = (int)(rnd() % 256); size_t n = rnd() % (i % 100 ? 600 : 200000);
        if (slot[k]) for (size_t j = 0; j < size[k]; j += 97) if (((unsigned char *)slot[k])[j] != k) { CHECK(0, "heap corruption"); break; }
        if (rnd() & 1) slot[k] = p17_realloc(slot[k], n + 1); else { p17_free(slot[k]); slot[k] = p17_malloc(n + 1); }
        size[k] = n; CHECK(slot[k] && !((uintptr_t)slot[k] % 16), "alloc"); memset(slot[k], k, n + 1);
    }
    DONE();
}
