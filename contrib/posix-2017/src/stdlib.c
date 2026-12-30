/* <stdlib.h>, <inttypes.h>: conversions, integer arithmetic, sorting, random numbers, environment. */
#include <ctype.h>
#include <errno.h>
#include <inttypes.h>
#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <wchar.h>

/* Shared integer parser. Returns the magnitude, sets *neg and *ovf. */
#define PARSE(NAME, CH) \
static uintmax_t NAME(const CH *s, CH **end, int base, uintmax_t lim, int *neg, int *ovf) { \
    const CH *p = s; uintmax_t v = 0; int any = 0; \
    *neg = *ovf = 0; \
    if (base < 0 || base == 1 || base > 36) { errno = EINVAL; if (end) *end = (CH *)s; return 0; } \
    while (*p == ' ' || (*p >= '\t' && *p <= '\r')) p++; \
    if (*p == '+' || *p == '-') *neg = *p++ == '-'; \
    if ((base == 0 || base == 16) && p[0] == '0' && (p[1] | 32) == 'x' && \
        ((p[2] >= '0' && p[2] <= '9') || ((p[2] | 32) >= 'a' && (p[2] | 32) <= 'f'))) p += 2, base = 16; \
    else if (base == 0) base = *p == '0' ? 8 : 10; \
    for (;; p++) { \
        int d; \
        if (*p >= '0' && *p <= '9') d = (int)*p - '0'; \
        else if (*p >= 'a' && *p <= 'z') d = (int)*p - 'a' + 10; \
        else if (*p >= 'A' && *p <= 'Z') d = (int)*p - 'A' + 10; \
        else break; \
        if (d >= base) break; \
        any = 1; \
        if (v > (lim - (unsigned)d) / (unsigned)base) *ovf = 1; else v = v * (unsigned)base + (unsigned)d; \
    } \
    if (end) *end = (CH *)(any ? p : s); \
    return v; \
}
PARSE(parse, char)
PARSE(wparse, wchar_t)

#define SIGNED(NAME, P, CH, T, MIN, MAX) \
T NAME(const CH *restrict s, CH **restrict end, int base) { \
    int neg, ovf; uintmax_t v = P(s, end, base, UINTMAX_MAX, &neg, &ovf); \
    uintmax_t lim = neg ? (uintmax_t)(MAX) + 1 : (uintmax_t)(MAX); \
    if (ovf || v > lim) { errno = ERANGE; return neg ? (MIN) : (MAX); } \
    return neg ? (T)(0 - v) : (T)v; \
}
#define UNSIGNED(NAME, P, CH, T, MAX) \
T NAME(const CH *restrict s, CH **restrict end, int base) { \
    int neg, ovf; uintmax_t v = P(s, end, base, (MAX), &neg, &ovf); \
    if (ovf) { errno = ERANGE; return (MAX); } \
    return neg ? (T)(0 - (T)v) : (T)v; \
}
SIGNED(strtol, parse, char, long, LONG_MIN, LONG_MAX)
SIGNED(strtoll, parse, char, long long, LLONG_MIN, LLONG_MAX)
SIGNED(strtoimax, parse, char, intmax_t, INTMAX_MIN, INTMAX_MAX)
UNSIGNED(strtoul, parse, char, unsigned long, ULONG_MAX)
UNSIGNED(strtoull, parse, char, unsigned long long, ULLONG_MAX)
UNSIGNED(strtoumax, parse, char, uintmax_t, UINTMAX_MAX)
SIGNED(wcstol, wparse, wchar_t, long, LONG_MIN, LONG_MAX)
SIGNED(wcstoll, wparse, wchar_t, long long, LLONG_MIN, LLONG_MAX)
SIGNED(wcstoimax, wparse, wchar_t, intmax_t, INTMAX_MIN, INTMAX_MAX)
UNSIGNED(wcstoul, wparse, wchar_t, unsigned long, ULONG_MAX)
UNSIGNED(wcstoull, wparse, wchar_t, unsigned long long, ULLONG_MAX)
UNSIGNED(wcstoumax, wparse, wchar_t, uintmax_t, UINTMAX_MAX)

int atoi(const char *s) { return (int)strtol(s, NULL, 10); }
long atol(const char *s) { return strtol(s, NULL, 10); }
long long atoll(const char *s) { return strtoll(s, NULL, 10); }
int abs(int v) { return v < 0 ? -v : v; }
long labs(long v) { return v < 0 ? -v : v; }
long long llabs(long long v) { return v < 0 ? -v : v; }
intmax_t imaxabs(intmax_t v) { return v < 0 ? -v : v; }
div_t div(int a, int b) { return (div_t){a / b, a % b}; }
ldiv_t ldiv(long a, long b) { return (ldiv_t){a / b, a % b}; }
lldiv_t lldiv(long long a, long long b) { return (lldiv_t){a / b, a % b}; }
imaxdiv_t imaxdiv(intmax_t a, intmax_t b) { return (imaxdiv_t){a / b, a % b}; }

static void swap(char *a, char *b, size_t n) { while (n--) { char t = *a; *a++ = *b; *b++ = t; } }
/* Heapsort: in place, O(n log n) worst case. */
static void sift(char *a, size_t i, size_t n, size_t sz, int (*cmp)(const void *, const void *)) {
    for (size_t c; (c = 2 * i + 1) < n; i = c) {
        if (c + 1 < n && cmp(a + c * sz, a + (c + 1) * sz) < 0) c++;
        if (cmp(a + i * sz, a + c * sz) >= 0) return;
        swap(a + i * sz, a + c * sz, sz);
    }
}
void qsort(void *base, size_t n, size_t sz, int (*cmp)(const void *, const void *)) {
    char *a = base;
    for (size_t i = n / 2; i--;) sift(a, i, n, sz, cmp);
    while (n > 1) { swap(a, a + --n * sz, sz); sift(a, 0, n, sz, cmp); }
}
void *bsearch(const void *key, const void *base, size_t n, size_t sz, int (*cmp)(const void *, const void *)) {
    const char *a = base;
    while (n) {
        const char *m = a + n / 2 * sz;
        int c = cmp(key, m);
        if (!c) return (void *)m;
        if (c > 0) { a = m + sz; n -= n / 2 + 1; } else n /= 2;
    }
    return NULL;
}

/* rand: the sample generator given in the POSIX rationale. */
static unsigned long randnext = 1;
int rand_r(unsigned *seed) {
    unsigned long n = *seed; int r = 0;
    for (int i = 0; i < 3; i++) { n = n * 1103515245 + 12345; r = r << 11 ^ (int)(n / 65536 % 2048); }
    *seed = (unsigned)n;
    return r & RAND_MAX;
}
int rand(void) { unsigned s = (unsigned)randnext; int r = rand_r(&s); randnext = s; return r; }
void srand(unsigned seed) { randnext = seed; }

/* random family: additive lagged Fibonacci generator kept in the caller's state array. */
static uint32_t defstate[32];
static uint32_t *rstate = defstate;
static int seeded;
/* state[0] = degree<<16 | position */
static void rseed(uint32_t *st, unsigned seed) {
    unsigned deg = st[0] >> 16; uint64_t x = seed ? seed : 1;
    for (unsigned i = 1; i <= deg; i++) { x = x * 6364136223846793005ULL + 1; st[i] = (uint32_t)(x >> 32); }
    st[1] |= 1;
    st[0] = deg << 16;
}
void srandom(unsigned seed) { if (!seeded) defstate[0] = 31u << 16, seeded = 1; rseed(rstate, seed); }
long random(void) {
    if (!seeded) srandom(1);
    unsigned deg = rstate[0] >> 16, pos = rstate[0] & 0xffff, lag = (pos + 3) % deg;
    uint32_t v = rstate[1 + pos] += rstate[1 + lag];
    rstate[0] = deg << 16 | (pos + 1) % deg;
    return (long)(v >> 1);
}
char *initstate(unsigned seed, char *state, size_t n) {
    if (n < 16 || (uintptr_t)state % 4) { errno = EINVAL; return NULL; }
    if (!seeded) srandom(1);
    char *old = (char *)rstate;
    unsigned deg = n >= 128 ? 31 : (unsigned)(n / 4 - 1);
    rstate = (uint32_t *)state; rstate[0] = deg << 16;
    rseed(rstate, seed);
    return old;
}
char *setstate(char *state) {
    if (!seeded) srandom(1);
    char *old = (char *)rstate;
    rstate = (uint32_t *)state;
    return old;
}

/* drand48 family: the 48-bit linear congruential formula mandated by POSIX. */
#define M48 ((1ULL << 48) - 1)
static uint64_t x48 = 0x1234abcd330eULL, a48 = 0x5deece66dULL, c48 = 0xb;
static uint64_t step(unsigned short s[3]) {
    uint64_t x = (uint64_t)s[0] | (uint64_t)s[1] << 16 | (uint64_t)s[2] << 32;
    x = (a48 * x + c48) & M48;
    s[0] = (unsigned short)x; s[1] = (unsigned short)(x >> 16); s[2] = (unsigned short)(x >> 32);
    return x;
}
static uint64_t next48(void) { return x48 = (a48 * x48 + c48) & M48; }
double erand48(unsigned short s[3]) { return (double)step(s) / 281474976710656.0; }
double drand48(void) { return (double)next48() / 281474976710656.0; }
long nrand48(unsigned short s[3]) { return (long)(step(s) >> 17); }
long lrand48(void) { return (long)(next48() >> 17); }
long jrand48(unsigned short s[3]) { return (int32_t)(step(s) >> 16); }
long mrand48(void) { return (int32_t)(next48() >> 16); }
void srand48(long v) { x48 = ((uint64_t)(uint32_t)v << 16) | 0x330e; a48 = 0x5deece66dULL; c48 = 0xb; }
unsigned short *seed48(unsigned short s[3]) {
    static unsigned short old[3];
    for (int i = 0; i < 3; i++) old[i] = (unsigned short)(x48 >> 16 * i);
    x48 = (uint64_t)s[0] | (uint64_t)s[1] << 16 | (uint64_t)s[2] << 32;
    a48 = 0x5deece66dULL; c48 = 0xb;
    return old;
}
void lcong48(unsigned short p[7]) {
    x48 = (uint64_t)p[0] | (uint64_t)p[1] << 16 | (uint64_t)p[2] << 32;
    a48 = (uint64_t)p[3] | (uint64_t)p[4] << 16 | (uint64_t)p[5] << 32;
    c48 = p[6];
}

static const char b64[] = "./0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
long a64l(const char *s) {
    uint32_t v = 0;
    for (int i = 0; i < 6 && s[i]; i++) {
        const char *p = strchr(b64, s[i]);
        if (!p) break;
        v |= (uint32_t)(p - b64) << 6 * i;
    }
    return (int32_t)v;
}
char *l64a(long n) {
    static char buf[7]; int i = 0;
    for (uint32_t v = (uint32_t)n; v; v >>= 6) buf[i++] = b64[v & 63];
    buf[i] = 0;
    return buf;
}
int getsubopt(char **opt, char *const *keys, char **value) {
    char *s = *opt, *end = s + strcspn(s, ",");
    if (*end) *end++ = 0;
    *opt = end;
    char *eq = strchr(s, '=');
    size_t len = eq ? (size_t)(eq - s) : strlen(s);
    for (int i = 0; keys[i]; i++)
        if (strlen(keys[i]) == len && !strncmp(keys[i], s, len)) { *value = eq ? eq + 1 : NULL; return i; }
    *value = s;
    return -1;
}
void swab(const void *restrict src, void *restrict dst, ssize_t n) {
    const char *s = src; char *d = dst;
    for (ssize_t i = 0; i + 1 < n; i += 2) { d[i] = s[i + 1]; d[i + 1] = s[i]; }
}

/* Environment */
extern char **environ;
static char **ownenv;
static int findenv(const char *name, size_t len) {
    for (int i = 0; environ && environ[i]; i++)
        if (!strncmp(environ[i], name, len) && environ[i][len] == '=') return i;
    return -1;
}
char *getenv(const char *name) {
    size_t len = strlen(name);
    int i = findenv(name, len);
    return i < 0 || !len ? NULL : environ[i] + len + 1;
}
static int addenv(char *entry, size_t len) {
    int i = findenv(entry, len);
    if (i >= 0) { environ[i] = entry; return 0; }
    size_t n = 0;
    while (environ && environ[n]) n++;
    char **e = malloc((n + 2) * sizeof *e);
    if (!e) return -1;
    if (n) memcpy(e, environ, n * sizeof *e);
    e[n] = entry; e[n + 1] = NULL;
    free(ownenv);
    environ = ownenv = e;
    return 0;
}
int putenv(char *s) {
    char *eq = strchr(s, '=');
    if (!eq) { errno = EINVAL; return -1; }
    return addenv(s, (size_t)(eq - s));
}
int setenv(const char *name, const char *value, int overwrite) {
    if (!name || !*name || strchr(name, '=')) { errno = EINVAL; return -1; }
    size_t n = strlen(name), v = strlen(value);
    if (!overwrite && findenv(name, n) >= 0) return 0;
    char *s = malloc(n + v + 2);
    if (!s) return -1;
    memcpy(s, name, n); s[n] = '='; memcpy(s + n + 1, value, v + 1);
    if (addenv(s, n)) { free(s); return -1; }
    return 0;
}
int unsetenv(const char *name) {
    if (!name || !*name || strchr(name, '=')) { errno = EINVAL; return -1; }
    size_t len = strlen(name);
    for (int i; (i = findenv(name, len)) >= 0;)
        for (; environ[i]; i++) environ[i] = environ[i + 1];
    return 0;
}
