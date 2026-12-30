/* strtof/strtod/strtold and wide variants: correctly rounded (round half even) with big integers. */
#include <errno.h>
#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#define WORDS 2400
#define MAXDIG 11600
typedef struct { int n; uint32_t w[WORDS]; } Big;

static void muladd(Big *a, uint32_t m, uint32_t add) {
    uint64_t c = add;
    for (int i = 0; i < a->n; i++) { c += (uint64_t)a->w[i] * m; a->w[i] = (uint32_t)c; c >>= 32; }
    if (c && a->n < WORDS) a->w[a->n++] = (uint32_t)c;
}
static int bits(const Big *a) { return a->n ? a->n * 32 - __builtin_clz(a->w[a->n - 1]) : 0; }
static void shl(Big *a, int k) {
    if (!a->n) return;
    int q = k / 32, r = k % 32, n = a->n;
    a->w[n + q] = 0;
    for (int i = n - 1; i >= 0; i--) {
        uint64_t v = (uint64_t)a->w[i] << r;
        a->w[i + q + 1] |= (uint32_t)(v >> 32);
        a->w[i + q] = (uint32_t)v;
    }
    memset(a->w, 0, (size_t)q * 4);
    a->n = n + q + 1;
    while (a->n && !a->w[a->n - 1]) a->n--;
}
static int cmp(const Big *a, const Big *b) {
    if (a->n != b->n) return a->n < b->n ? -1 : 1;
    for (int i = a->n; i--;) if (a->w[i] != b->w[i]) return a->w[i] < b->w[i] ? -1 : 1;
    return 0;
}
static void sub(Big *a, const Big *b) {
    int64_t borrow = 0;
    for (int i = 0; i < a->n; i++) {
        int64_t v = (int64_t)a->w[i] - (i < b->n ? b->w[i] : 0) - borrow;
        borrow = v < 0; a->w[i] = (uint32_t)v;
    }
    while (a->n && !a->w[a->n - 1]) a->n--;
}

/* Round q*2^e (plus sticky) into a format with `prec` bits and minimum exponent emin. */
static long double pack(unsigned __int128 q, int e, int sticky, int prec, int emin, int emax) {
    if (!q) return 0;
    int len = 0; for (unsigned __int128 t = q; t; t >>= 1) len++;
    int msb = e + len - 1;                  /* exponent of the leading bit */
    int keep = prec;
    if (msb < emin) keep -= emin - msb;     /* subnormal */
    int drop = len - keep;
    if (keep < 0) { errno = ERANGE; return 0; }
    if (drop > 0) {
        unsigned __int128 half = (unsigned __int128)1 << (drop - 1), rest = q & ((half << 1) - 1);
        q = drop >= 128 ? 0 : q >> drop; e += drop;
        if (rest > half || (rest == half && (sticky || (q & 1)))) q++;
        if (msb < emin && (rest || sticky)) errno = ERANGE;
    }
    if (!q) { errno = ERANGE; return 0; }
    long double r = ldexpl((long double)(uint64_t)(q >> 64), 64 + e) + ldexpl((long double)(uint64_t)q, e);
    if (r >= ldexpl(1.0L, emax)) { errno = ERANGE; return (long double)INFINITY; }
    return r;
}

static int digit(int c) {
    if (c >= '0' && c <= '9') return c - '0';
    c |= 32;
    return c >= 'a' && c <= 'z' ? c - 'a' + 10 : 99;
}
static int match(const char *p, const char *word) {
    int i = 0;
    for (; word[i]; i++) if ((p[i] | 32) != word[i]) return 0;
    return i;
}

static long double parse(const char *s, char **end, int prec, int emin, int emax) {
    const char *p = s;
    int neg = 0;
    while (*p == ' ' || (*p >= '\t' && *p <= '\r')) p++;
    if (*p == '+' || *p == '-') neg = *p++ == '-';
    long double r;
    if (match(p, "inf")) { p += match(p, "infinity") ? 8 : 3; r = (long double)INFINITY; goto done; }
    if (match(p, "nan")) {
        p += 3;
        if (*p == '(') { const char *q = p + 1; while (digit(*q) < 36 || *q == '_') q++; if (*q == ')') p = q + 1; }
        r = (long double)NAN; goto done;
    }
    int hex = p[0] == '0' && (p[1] | 32) == 'x' && (digit(p[2]) < 16 || (p[2] == '.' && digit(p[3]) < 16));
    int base = hex ? 16 : 10;
    if (hex) p += 2;
    static __thread char sig[MAXDIG];
    int nsig = 0, any = 0, dot = 0, sticky = 0;
    long exp = 0;                             /* power of base applied to the stored digits */
    for (;; p++) {
        if (*p == '.' && !dot) { dot = 1; continue; }
        int d = digit(*p);
        if (d >= base) break;
        any = 1;
        if (!nsig && !d) { if (dot) exp--; continue; }
        if (nsig < (hex ? 30 : MAXDIG)) { sig[nsig++] = (char)d; if (dot) exp--; }
        else { sticky |= d != 0; if (!dot) exp++; }
    }
    if (!any) { if (end) *end = (char *)s; return 0; }
    long ex = 0;
    if ((*p | 32) == (hex ? 'p' : 'e')) {
        const char *q = p + 1; int eneg = 0;
        if (*q == '+' || *q == '-') eneg = *q++ == '-';
        if (digit(*q) < 10) {
            for (; digit(*q) < 10; q++) if (ex < 100000000) ex = ex * 10 + digit(*q);
            if (eneg) ex = -ex;
            p = q;
        }
    }
    if (!nsig) { r = 0; goto done; }
    if (hex) {
        unsigned __int128 q = 0;
        for (int i = 0; i < nsig; i++) q = q << 4 | (unsigned)sig[i];
        long e = exp * 4 + ex;
        if (e > 100000) e = 100000;
        if (e < -100000) e = -100000;
        r = pack(q, (int)e, sticky, prec, emin, emax);
        goto done;
    }
    long e10 = exp + ex;
    if (e10 + nsig > 5000) { errno = ERANGE; r = (long double)INFINITY; goto done; }
    if (e10 + nsig < -5000) { errno = ERANGE; r = 0; goto done; }
    static __thread Big num, den;
    num.n = 0; den.n = 0;
    for (int i = 0; i < nsig; i++) muladd(&num, 10, (uint32_t)sig[i]);
    if (sticky) { muladd(&num, 10, 1); e10--; }
    muladd(&den, 1, 1);
    for (long i = 0; i < e10; i++) muladd(&num, 10, 0);
    for (long i = 0; i < -e10; i++) muladd(&den, 10, 0);
    /* scale so that the quotient has prec+2 or prec+3 bits */
    int shift = prec + 2 - (bits(&num) - bits(&den));
    if (shift > 0) shl(&num, shift); else shl(&den, -shift);
    int top = bits(&num) - bits(&den);
    unsigned __int128 q = 0;
    static __thread Big t;
    for (int i = top; i >= 0; i--) {
        t = den; shl(&t, i);
        q <<= 1;
        if (cmp(&num, &t) >= 0) { sub(&num, &t); q |= 1; }
    }
    r = pack(q, -shift, num.n != 0, prec, emin, emax);
done:
    if (end) *end = (char *)p;
    return neg ? -r : r;
}

float strtof(const char *restrict s, char **restrict e) { return (float)parse(s, e, FLT_MANT_DIG, FLT_MIN_EXP - 1, FLT_MAX_EXP); }
double strtod(const char *restrict s, char **restrict e) { return (double)parse(s, e, DBL_MANT_DIG, DBL_MIN_EXP - 1, DBL_MAX_EXP); }
long double strtold(const char *restrict s, char **restrict e) { return parse(s, e, LDBL_MANT_DIG, LDBL_MIN_EXP - 1, LDBL_MAX_EXP); }
double atof(const char *s) { return strtod(s, NULL); }

/* Wide versions: number syntax is ASCII, so narrow the candidate prefix and reuse the parser. */
#define WIDE(NAME, T, F) \
T NAME(const wchar_t *restrict s, wchar_t **restrict end) { \
    size_t n = 0; while (s[n] > 0 && s[n] < 128) n++; \
    char *buf = malloc(n + 1), *e; \
    if (!buf) { if (end) *end = (wchar_t *)s; return 0; } \
    for (size_t i = 0; i < n; i++) buf[i] = (char)s[i]; \
    buf[n] = 0; \
    T r = F(buf, &e); \
    if (end) *end = (wchar_t *)s + (e - buf); \
    free(buf); \
    return r; \
}
WIDE(wcstof, float, strtof)
WIDE(wcstod, double, strtod)
WIDE(wcstold, long double, strtold)
