/* Formatted output. Floating point conversions are exact (big decimal expansion, round half even).
 * The wide family shares this engine: widths and precisions then count characters. */
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <wchar.h>

typedef struct Sink {
    char *buf; size_t cap, len;          /* string target */
    FILE *file; int fd;                  /* stream or descriptor target */
    int err, wide;
} Sink;

static void emit(Sink *s, const char *p, size_t n) {
    if (s->file) { if (n && fwrite(p, 1, n, s->file) != n) s->err = 1; }
    else if (s->fd >= 0) {
        for (size_t off = 0; off < n && !s->err;) {
            ssize_t w = write(s->fd, p + off, n - off);
            if (w < 0) { if (errno != EINTR) s->err = 1; } else off += (size_t)w;
        }
    } else if (s->len < s->cap) {
        size_t room = s->cap - s->len;
        memcpy(s->buf + s->len, p, n < room ? n : room);
    }
    if (s->wide) { for (size_t i = 0; i < n; i++) s->len += (p[i] & 0xc0) != 0x80; }
    else s->len += n;
}
static void pad(Sink *s, char c, long n) {
    char block[64];
    memset(block, c, sizeof block);
    while (n > 0) { size_t k = n < 64 ? (size_t)n : 64; emit(s, block, k); n -= (long)k; }
}

/* Exact decimal expansion of a finite, non-negative long double.
 * Writes significant digits to out; value = 0.d1d2d3... * 10^*point. */
#define LIMBS 2100
static void bigmul(uint32_t *a, int *n, uint32_t m) {
    uint64_t carry = 0;
    for (int i = 0; i < *n; i++) { uint64_t v = (uint64_t)a[i] * m + carry; a[i] = v % 1000000000; carry = v / 1000000000; }
    while (carry) { a[(*n)++] = carry % 1000000000; carry /= 1000000000; }
}
static int decimal(long double x, char *out, int *point) {
    if (x == 0) { out[0] = '0'; *point = 1; return 1; }
    uint32_t a[LIMBS]; int n = 0, e;
    long double f = frexpl(x, &e);
    uint64_t m = (uint64_t)ldexpl(f, 64);
    e -= 64;
    while (!(m & 1)) m >>= 1, e++;
    for (uint64_t t = m; t; t /= 1000000000) a[n++] = t % 1000000000;
    for (int k = e; k > 0; k -= 29) bigmul(a, &n, 1u << (k < 29 ? k : 29));
    for (int k = -e; k > 0; k -= 13) {
        uint32_t p = 1; for (int i = 0; i < (k < 13 ? k : 13); i++) p *= 5;
        bigmul(a, &n, p);
    }
    int len = 0;
    { uint32_t top = a[n - 1]; char t[10]; int k = 0; do t[k++] = '0' + top % 10; while (top /= 10); while (k) out[len++] = t[--k]; }
    for (int i = n - 2; i >= 0; i--) { uint32_t v = a[i]; for (int k = 8; k >= 0; k--) { out[len + k] = '0' + v % 10; v /= 10; } len += 9; }
    *point = len + (e < 0 ? e : 0);
    return len;
}
/* Round the digit string to `keep` digits; may grow the point. Returns new length. */
static int roundat(char *d, int len, int keep, int *point) {
    if (keep >= len) return len;
    if (keep < 0) { d[0] = '0'; return 0; }
    int up = d[keep] > '5';
    if (d[keep] == '5') {
        for (int i = keep + 1; i < len; i++) if (d[i] != '0') { up = 1; break; }
        if (!up) up = keep > 0 && (d[keep - 1] & 1);
    }
    if (up) {
        int i = keep - 1;
        while (i >= 0 && d[i] == '9') d[i--] = '0';
        if (i >= 0) d[i]++;
        else { memmove(d + 1, d, (size_t)keep); d[0] = '1'; keep++; (*point)++; }
    }
    return keep;
}

#define LEFT 1
#define PLUS 2
#define SPACE 4
#define ALT 8
#define ZERO 16

/* Emit prefix + body with field width; `zeros` extra leading zeros belong to the number. */
static void field(Sink *s, int fl, long width, const char *prefix, long zeros, const char *body, size_t n) {
    long total = (long)strlen(prefix) + zeros + (long)n;
    if (!(fl & (LEFT | ZERO))) pad(s, ' ', width - total);
    emit(s, prefix, strlen(prefix));
    if ((fl & (LEFT | ZERO)) == ZERO) pad(s, '0', width - total);
    pad(s, '0', zeros);
    emit(s, body, n);
    if (fl & LEFT) pad(s, ' ', width - total);
}

static int fmtfloat(Sink *s, long double v, int fl, long width, long prec, char conv) {
    char sign[4] = "";
    if (signbit(v)) strcpy(sign, "-"), v = -v;
    else if (fl & PLUS) strcpy(sign, "+");
    else if (fl & SPACE) strcpy(sign, " ");
    int upper = conv < 'a';
    char kind = conv | 32;
    if (!isfinite(v)) {
        const char *w = isnan(v) ? (upper ? "NAN" : "nan") : (upper ? "INF" : "inf");
        field(s, fl & ~ZERO, width, sign, 0, w, 3);
        return 0;
    }
    if (kind == 'a') {
        const char *hex = upper ? "0123456789ABCDEF" : "0123456789abcdef";
        int e = 0; uint64_t m = 0;
        if (v != 0) { long double f = frexpl(v, &e); m = (uint64_t)ldexpl(f, 64); e -= 1; }
        /* leading digit 1, 63 fraction bits left aligned in 64 */
        uint64_t frac = m << 1; int lead = m ? 1 : 0;
        int digits = 16;
        if (prec < 0) { while (digits && !(frac >> (64 - 4 * digits) & 15)) digits--; prec = digits; }
        else if (prec < 16) {
            int drop = 64 - 4 * (int)prec;
            uint64_t rest = drop == 64 ? frac : frac & ((1ULL << drop) - 1), half = 1ULL << (drop - 1);
            uint64_t kept = drop == 64 ? 0 : frac >> drop;
            int odd = prec ? (int)(kept & 1) : lead & 1;
            if (rest > half || (rest == half && odd)) {
                kept++;
                if (!prec || kept >> (4 * prec)) lead++, kept = 0;
            }
            frac = drop == 64 ? 0 : kept << drop;
        }
        char body[96]; int n = 0;
        body[n++] = hex[lead];
        if (prec || (fl & ALT)) body[n++] = '.';
        for (int i = 0; i < prec && i < 16; i++) body[n++] = hex[frac >> (60 - 4 * i) & 15];
        for (long i = 16; i < prec && n < 80; i++) body[n++] = '0';
        n += snprintf(body + n, sizeof body - (size_t)n, "%c%+d", upper ? 'P' : 'p', e);
        strcat(sign, upper ? "0X" : "0x");
        field(s, fl, width, sign, 0, body, (size_t)n);
        return 0;
    }
    char digits[LIMBS * 9 + 2]; int point;
    int len = decimal(v, digits, &point);
    if (prec < 0) prec = 6;
    int exp10 = 0, sci = kind == 'e', strip = 0;
    if (kind == 'g') {
        long p = prec ? prec : 1;
        len = roundat(digits, len, p > len ? len : (int)p, &point);
        exp10 = v == 0 ? 0 : point - 1;
        if (p > exp10 && exp10 >= -4) prec = p - 1 - exp10;
        else sci = 1, prec = p - 1;
        strip = !(fl & ALT);
    }
    if (sci) {
        long keep = prec + 1;
        len = roundat(digits, len, keep > len ? len : (int)keep, &point);
        exp10 = v == 0 ? 0 : point - 1;
    } else {
        long keep = point + prec;
        len = roundat(digits, len, keep > len ? len : keep < -1 ? -1 : (int)keep, &point);
    }
    /* digit at position i (0 = first significant), zero outside the stored range */
#define DIG(i) ((i) >= 0 && (i) < len ? digits[i] : '0')
    long ipos = sci ? 1 : point > 0 ? point : 1;          /* digits before the radix character */
    long first = sci ? 0 : point > 0 ? 0 : point - 1;      /* index of first integer digit */
    long fdigits = prec;
    if (strip) while (fdigits > 0 && DIG(first + ipos + fdigits - 1) == '0') fdigits--;
    char ebuf[16] = ""; int elen = 0;
    if (sci) elen = snprintf(ebuf, sizeof ebuf, "%c%c%02d", upper ? 'E' : 'e', exp10 < 0 ? '-' : '+', abs(exp10));
    int dot = fdigits > 0 || (fl & ALT);
    long total = (long)strlen(sign) + ipos + dot + fdigits + elen;
    if (!(fl & (LEFT | ZERO))) pad(s, ' ', width - total);
    emit(s, sign, strlen(sign));
    if ((fl & (LEFT | ZERO)) == ZERO) pad(s, '0', width - total);
    for (long i = 0; i < ipos; i++) { char c = DIG(first + i); emit(s, &c, 1); }
    if (dot) emit(s, ".", 1);
    for (long i = 0; i < fdigits; i++) { char c = DIG(first + ipos + i); emit(s, &c, 1); }
    emit(s, ebuf, (size_t)elen);
    if (fl & LEFT) pad(s, ' ', width - total);
    return 0;
#undef DIG
}

enum { L_NONE, L_HH, L_H, L_L, L_LL, L_J, L_Z, L_T, L_LD };
union arg { uintmax_t i; long double f; void *p; };

static int typeof_conv(char c, int len) {   /* argument class */
    if (strchr("fFeEgGaA", c)) return len == L_LD ? 'D' : 'd';
    if (c == 's' || c == 'p' || c == 'n' || c == 'S') return 'p';
    if (c == 'c' || c == 'C') return 'i';
    return len == L_NONE || len == L_HH || len == L_H ? 'i' : len == L_L ? 'l' : len == L_LL ? 'q' : len == L_J ? 'j' : len == L_Z ? 'z' : 't';
}
static union arg fetch(va_list *ap, int type) {
    union arg a = {0};
    switch (type) {
    case 'd': a.f = va_arg(*ap, double); break;
    case 'D': a.f = va_arg(*ap, long double); break;
    case 'p': a.p = va_arg(*ap, void *); break;
    case 'l': a.i = (uintmax_t)va_arg(*ap, long); break;
    case 'q': a.i = (uintmax_t)va_arg(*ap, long long); break;
    case 'j': a.i = va_arg(*ap, uintmax_t); break;
    case 'z': a.i = va_arg(*ap, size_t); break;
    case 't': a.i = (uintmax_t)va_arg(*ap, ptrdiff_t); break;
    default: a.i = (uintmax_t)va_arg(*ap, int); break;
    }
    return a;
}
static long number(const char **p) { long v = 0; while (**p >= '0' && **p <= '9') { if (v < INT_MAX) v = v * 10 + (**p - '0'); (*p)++; } return v; }
static int length(const char **p) {
    switch (**p) {
    case 'h': if (*++*p == 'h') { ++*p; return L_HH; } return L_H;
    case 'l': if (*++*p == 'l') { ++*p; return L_LL; } return L_L;
    case 'j': ++*p; return L_J;
    case 'z': ++*p; return L_Z;
    case 't': ++*p; return L_T;
    case 'L': ++*p; return L_LD;
    }
    return L_NONE;
}

#define MAXPOS 64
/* %n$ support: first pass records the type of each position. */
static int positional(const char *f, va_list *ap, union arg *args) {
    int types[MAXPOS + 1] = {0}, max = 0;
    while ((f = strchr(f, '%'))) {
        f++;
        if (*f == '%') { f++; continue; }
        long pos = number(&f);
        if (pos < 1 || pos > MAXPOS || *f++ != '$') return -1;
        while (*f && strchr("-+ #0'", *f)) f++;
        for (int part = 0; part < 2; part++) {
            if (part == 1) { if (*f != '.') break; f++; }
            if (*f == '*') {
                f++; long q = number(&f);
                if (q < 1 || q > MAXPOS || *f++ != '$') return -1;
                types[q] = 'i'; if (q > max) max = (int)q;
            } else number(&f);
        }
        int len = length(&f);
        types[pos] = typeof_conv(*f, len);
        if (pos > max) max = (int)pos;
    }
    for (int i = 1; i <= max; i++) { if (!types[i]) return -1; args[i] = fetch(ap, types[i]); }
    return 0;
}

static int format(Sink *s, const char *f, va_list in) {
    va_list ap;
    va_copy(ap, in);
    union arg args[MAXPOS + 1];
    int pos_mode = 0;
    const char *first = f;
    while ((first = strchr(first, '%')) && first[1] == '%') first += 2;
    if (first) {
        const char *p = first + 1;
        if (number(&p) && *p == '$') {
            pos_mode = 1;
            if (positional(f, &ap, args)) { va_end(ap); errno = EINVAL; return -1; }
        }
    }
    while (*f) {
        const char *pct = strchr(f, '%');
        if (!pct) { emit(s, f, strlen(f)); break; }
        emit(s, f, (size_t)(pct - f));
        f = pct + 1;
        if (*f == '%') { emit(s, "%", 1); f++; continue; }
        long pos = 0;
        if (pos_mode) { pos = number(&f); f++; }
        int fl = 0;
        for (;; f++) {
            if (*f == '-') fl |= LEFT; else if (*f == '+') fl |= PLUS; else if (*f == ' ') fl |= SPACE;
            else if (*f == '#') fl |= ALT; else if (*f == '0') fl |= ZERO; else if (*f != '\'') break;
        }
        long width = 0, prec = -1;
        if (*f == '*') {
            f++;
            if (pos_mode) { width = (int)args[number(&f)].i; f++; } else width = va_arg(ap, int);
            if (width < 0) fl |= LEFT, width = -width;
        } else width = number(&f);
        if (*f == '.') {
            f++;
            if (*f == '*') {
                f++;
                if (pos_mode) { prec = (int)args[number(&f)].i; f++; } else prec = va_arg(ap, int);
                if (prec < 0) prec = -1;
            } else prec = number(&f);
        }
        int len = length(&f);
        char c = *f;
        if (!c) break;
        f++;
        if (c == 'C') c = 'c', len = L_L;
        if (c == 'S') c = 's', len = L_L;
        if (!strchr("diouxXfFeEgGaAcspn", c)) { errno = EINVAL; va_end(ap); return -1; }
        union arg a = pos_mode ? args[pos] : fetch(&ap, typeof_conv(c, len));
        switch (c) {
        case 'd': case 'i': case 'o': case 'u': case 'x': case 'X': {
            uintmax_t v = a.i; const char *prefix = "";
            int sig = c == 'd' || c == 'i';
            if (sig) {
                intmax_t sv = len == L_HH ? (signed char)v : len == L_H ? (short)v : len == L_NONE ? (int)v : (intmax_t)v;
                if (sv < 0) prefix = "-", v = 0 - (uintmax_t)sv;
                else v = (uintmax_t)sv, prefix = fl & PLUS ? "+" : fl & SPACE ? " " : "";
            } else {
                v = len == L_HH ? (unsigned char)v : len == L_H ? (unsigned short)v : len == L_NONE ? (unsigned)v :
                    len == L_L ? (unsigned long)v : v;
            }
            unsigned base = c == 'o' ? 8 : (c | 32) == 'x' ? 16 : 10;
            const char *hex = c == 'X' ? "0123456789ABCDEF" : "0123456789abcdef";
            char buf[24]; int n = 0;
            for (uintmax_t t = v; t; t /= base) buf[sizeof buf - 1 - n++] = hex[t % base];
            long zeros = (prec < 0 ? 1 : prec) - n;
            if (zeros < 0) zeros = 0;
            if (c == 'o' && (fl & ALT) && !zeros) zeros = 1;
            if ((fl & ALT) && v && (c | 32) == 'x') prefix = c == 'x' ? "0x" : "0X";
            if (prec >= 0) fl &= ~ZERO;
            field(s, fl, width, prefix, zeros, buf + sizeof buf - n, (size_t)n);
            break;
        }
        case 'c': {
            char buf[4]; size_t n = 1;
            if (len == L_L) { n = wcrtomb(buf, (wchar_t)a.i, NULL); if (n == (size_t)-1) { va_end(ap); return -1; } }
            else buf[0] = (char)a.i;
            field(s, fl & ~ZERO, width + (s->wide ? (long)n - 1 : 0), "", 0, buf, n);
            break;
        }
        case 's':
            if (len == L_L) {
                const wchar_t *w = a.p ? a.p : L"(null)";
                char buf[4]; size_t total = 0, count = 0, n;
                for (; w[count]; count++) {
                    if (s->wide) { if (prec >= 0 && count >= (size_t)prec) break; total++; continue; }
                    if (prec >= 0 && total >= (size_t)prec) break;
                    n = wcrtomb(buf, w[count], NULL);
                    if (n == (size_t)-1) { va_end(ap); return -1; }
                    if (prec >= 0 && total + n > (size_t)prec) break;
                    total += n;
                }
                if (!(fl & LEFT)) pad(s, ' ', width - (long)total);
                for (size_t i = 0; i < count; i++) emit(s, buf, wcrtomb(buf, w[i], NULL));
                if (fl & LEFT) pad(s, ' ', width - (long)total);
            } else {
                const char *str = a.p ? a.p : "(null)";
                size_t bytes = 0, chars = 0;
                if (!s->wide) bytes = chars = prec < 0 ? strlen(str) : strnlen(str, (size_t)prec);
                else for (; str[bytes]; bytes++) {          /* precision counts characters */
                    if ((str[bytes] & 0xc0) != 0x80) { if (prec >= 0 && chars == (size_t)prec) break; chars++; }
                }
                field(s, fl & ~ZERO, width + (long)(bytes - chars), "", 0, str, bytes);
            }
            break;
        case 'p':
            if (!a.p) field(s, fl & ~ZERO, width, "", 0, "(nil)", 5);
            else {
                char buf[20]; int n = snprintf(buf, sizeof buf, "%jx", (uintmax_t)(uintptr_t)a.p);
                field(s, fl, width, "0x", 0, buf, (size_t)n);
            }
            break;
        case 'n':
            switch (len) {
            case L_HH: *(signed char *)a.p = (signed char)s->len; break;
            case L_H: *(short *)a.p = (short)s->len; break;
            case L_NONE: *(int *)a.p = (int)s->len; break;
            default: *(long *)a.p = (long)s->len; break;
            }
            break;
        default:
            fmtfloat(s, a.f, fl, width, prec, c);
        }
    }
    va_end(ap);
    if (s->err) return -1;
    if (s->len > INT_MAX) { errno = EOVERFLOW; return -1; }
    return (int)s->len;
}

/* narrow copy of a wide format */
static char *narrow(const wchar_t *f) {
    size_t n = wcsrtombs(NULL, &(const wchar_t *){f}, 0, NULL);
    if (n == (size_t)-1) return NULL;
    char *out = malloc(n + 1);
    if (out) wcstombs(out, f, n + 1);
    return out;
}
int vfwprintf(FILE *restrict file, const wchar_t *restrict f, va_list ap) {
    char *nf = narrow(f);
    if (!nf) return -1;
    fwide(file, 1);
    Sink s = {.file = file, .fd = -1, .wide = 1};
    flockfile(file);
    int r = format(&s, nf, ap);
    funlockfile(file);
    free(nf);
    return r;
}
int vswprintf(wchar_t *restrict out, size_t n, const wchar_t *restrict f, va_list ap) {
    char *nf = narrow(f), *text = NULL;
    size_t len = 0;
    if (!nf) return -1;
    FILE *mem = open_memstream(&text, &len);
    if (!mem) { free(nf); return -1; }
    Sink s = {.file = mem, .fd = -1, .wide = 1};
    int r = format(&s, nf, ap);
    fclose(mem);
    free(nf);
    if (r >= 0) {
        if ((size_t)r >= n) { if (n) { size_t k = mbstowcs(out, text, n - 1); out[k == (size_t)-1 ? 0 : k] = 0; } errno = EOVERFLOW; r = -1; }
        else { mbstowcs(out, text, n); out[r] = 0; }
    }
    free(text);
    return r;
}
int vwprintf(const wchar_t *restrict f, va_list ap) { return vfwprintf(stdout, f, ap); }

int vsnprintf(char *restrict buf, size_t n, const char *restrict f, va_list ap) {
    Sink s = {.buf = buf, .cap = n ? n - 1 : 0, .fd = -1};
    int r = format(&s, f, ap);
    if (n) buf[s.len < s.cap ? s.len : s.cap] = 0;
    return r;
}
int vsprintf(char *restrict buf, const char *restrict f, va_list ap) { return vsnprintf(buf, INT_MAX, f, ap); }
int vfprintf(FILE *restrict file, const char *restrict f, va_list ap) {
    Sink s = {.file = file, .fd = -1};
    flockfile(file);
    int r = format(&s, f, ap);
    funlockfile(file);
    return r;
}
int vprintf(const char *restrict f, va_list ap) { return vfprintf(stdout, f, ap); }
int vdprintf(int fd, const char *restrict f, va_list ap) {
    if (fd < 0) { errno = EBADF; return -1; }
    Sink s = {.fd = fd};
    return format(&s, f, ap);
}
#define WRAP(decl, call) decl { va_list ap; va_start(ap, f); int r = call; va_end(ap); return r; }
WRAP(int snprintf(char *restrict b, size_t n, const char *restrict f, ...), vsnprintf(b, n, f, ap))
WRAP(int sprintf(char *restrict b, const char *restrict f, ...), vsprintf(b, f, ap))
WRAP(int fprintf(FILE *restrict s, const char *restrict f, ...), vfprintf(s, f, ap))
WRAP(int printf(const char *restrict f, ...), vfprintf(stdout, f, ap))
WRAP(int dprintf(int fd, const char *restrict f, ...), vdprintf(fd, f, ap))
WRAP(int fwprintf(FILE *restrict s, const wchar_t *restrict f, ...), vfwprintf(s, f, ap))
WRAP(int wprintf(const wchar_t *restrict f, ...), vfwprintf(stdout, f, ap))
WRAP(int swprintf(wchar_t *restrict b, size_t n, const wchar_t *restrict f, ...), vswprintf(b, n, f, ap))
