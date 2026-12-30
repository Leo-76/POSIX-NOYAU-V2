/* The printf engine, including exact decimal conversion of floating point. */
#include <errno.h>
#include <float.h>
#include <inttypes.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include "internal.h"

enum { LEFT = 1, PLUS = 2, SPACE = 4, ALT = 8, ZERO = 16 };
enum type { T_NONE, T_INT, T_LONG, T_LLONG, T_IMAX, T_SIZE, T_PTRDIFF, T_DOUBLE,
            T_LDOUBLE, T_PTR, T_WINT };

union value {
    uintmax_t u;
    long double f;
    void *p;
};

struct spec {
    int flags, width, prec;                 /* prec < 0: not given */
    int width_arg, prec_arg, value_arg;     /* positions, 0 if unused */
    char length, conv;                      /* length: H for hh, q for ll */
};

struct out {
    px_sink sink;
    void *ctx;
    size_t total;
    int failed;
};

static void put(struct out *o, const char *s, size_t n)
{
    if (n != 0 && !o->failed && o->sink(o->ctx, s, n) != 0)
        o->failed = 1;
    o->total += n;
}

static void repeat(struct out *o, char c, long n)
{
    char block[64];

    memset(block, c, sizeof block);
    for (; n > 0; n -= 64)
        put(o, block, n < 64 ? (size_t)n : 64);
}

/* Writes prefix, `zeros` zeros and body, padded to the field width. */
static void field(struct out *o, const struct spec *s, const char *prefix,
                  long zeros, const char *body, size_t len, int zero_ok)
{
    long pad = s->width - (long)strlen(prefix) - zeros - (long)len;

    if ((s->flags & ZERO) && !(s->flags & LEFT) && zero_ok && pad > 0) {
        zeros += pad;
        pad = 0;
    }
    if (!(s->flags & LEFT))
        repeat(o, ' ', pad);
    put(o, prefix, strlen(prefix));
    repeat(o, '0', zeros);
    put(o, body, len);
    if (s->flags & LEFT)
        repeat(o, ' ', pad);
}

static void integer(struct out *o, const struct spec *s, uintmax_t v)
{
    char buf[72], *end = buf + sizeof buf, *p = end;
    const char *prefix = "", *set = s->conv == 'X' ? "0123456789ABCDEF" : "0123456789abcdef";
    unsigned base = s->conv == 'o' ? 8 : s->conv == 'x' || s->conv == 'X' || s->conv == 'p' ? 16 : 10;
    long zeros = 0;
    int negative = 0;

    if (s->conv == 'd' || s->conv == 'i') {
        intmax_t sv = (intmax_t)v;

        switch (s->length) {
        case 'H': sv = (signed char)sv; break;
        case 'h': sv = (short)sv; break;
        case 0: sv = (int)sv; break;
        }
        negative = sv < 0;
        v = negative ? 0 - (uintmax_t)sv : (uintmax_t)sv;
        prefix = negative ? "-" : (s->flags & PLUS) ? "+" : (s->flags & SPACE) ? " " : "";
    } else {
        switch (s->length) {
        case 'H': v = (unsigned char)v; break;
        case 'h': v = (unsigned short)v; break;
        case 0: if (s->conv != 'p') v = (unsigned)v; break;
        }
    }
    if (v != 0 || s->prec != 0)
        do
            *--p = set[v % base];
        while ((v /= base) != 0);
    if (s->prec > end - p)
        zeros = s->prec - (end - p);
    if (s->conv == 'o' && (s->flags & ALT) && zeros == 0 && (p == end || *p != '0'))
        zeros = 1;
    if (s->conv == 'p' || ((s->flags & ALT) && base == 16 && !(p == end || (end - p == 1 && *p == '0'))))
        prefix = s->conv == 'X' ? "0X" : "0x";
    field(o, s, prefix, zeros, p, (size_t)(end - p), s->prec < 0);
}

/* ---- exact decimal expansion ---- */

#define WORDS 1300
#define DIGITS 11700

struct decimal {
    char d[DIGITS];         /* significant digits, without leading zeros */
    int n;                  /* number of digits (0 for zero) */
    int point;              /* value = 0.d[0]d[1]... * 10^point */
};

static void expand(long double v, struct decimal *out)
{
    uint32_t w[WORDS] = {0}, chunk[WORDS * 2];
    int n = 0, chunks = 0, exp, k = 0;
    uint64_t m;

    out->n = out->point = 0;
    if (v == 0)
        return;
    m = (uint64_t)ldexpl(frexpl(v, &exp), 64);
    exp -= 64;
    while ((m & 1) == 0) {
        m >>= 1;
        exp++;
    }
    w[0] = (uint32_t)m;
    w[1] = (uint32_t)(m >> 32);
    n = w[1] ? 2 : 1;
    /* m * 2^exp = (m * 5^-exp) / 10^-exp when exp is negative */
    if (exp < 0)
        k = -exp;
    for (int i = exp < 0 ? k : exp; i > 0;) {
        int step = i < 13 ? i : 13;
        uint32_t factor = 1;
        uint64_t carry = 0;

        for (int j = 0; j < step; j++)
            factor *= exp < 0 ? 5 : 2;
        for (int j = 0; j < n; j++) {
            carry += (uint64_t)w[j] * factor;
            w[j] = (uint32_t)carry;
            carry >>= 32;
        }
        if (carry != 0)
            w[n++] = (uint32_t)carry;
        i -= step;
    }
    while (n > 0) {
        uint64_t rem = 0;

        for (int j = n - 1; j >= 0; j--) {
            uint64_t cur = rem << 32 | w[j];

            w[j] = (uint32_t)(cur / 1000000000u);
            rem = cur % 1000000000u;
        }
        chunk[chunks++] = (uint32_t)rem;
        while (n > 0 && w[n - 1] == 0)
            n--;
    }
    for (int i = chunks - 1; i >= 0; i--) {
        char t[9];
        uint32_t c = chunk[i];
        int start = 0;

        for (int j = 8; j >= 0; j--, c /= 10)
            t[j] = (char)('0' + c % 10);
        if (out->n == 0)
            while (start < 8 && t[start] == '0')
                start++;
        memcpy(out->d + out->n, t + start, (size_t)(9 - start));
        out->n += 9 - start;
    }
    out->point = out->n - k;
}

/* Keeps `keep` significant digits, rounding half to even. */
static void round_to(struct decimal *x, long keep)
{
    int up = 0;

    if (keep >= x->n)
        return;
    if (keep < 0) {
        x->n = 0;
        return;
    }
    if (x->d[keep] > '5')
        up = 1;
    else if (x->d[keep] == '5') {
        for (long i = keep + 1; i < x->n && !up; i++)
            up = x->d[i] != '0';
        if (!up)
            up = keep > 0 && ((x->d[keep - 1] - '0') & 1);
    }
    x->n = (int)keep;
    if (!up)
        return;
    while (x->n > 0 && x->d[x->n - 1] == '9')
        x->n--;
    if (x->n == 0) {
        x->d[0] = '1';
        x->n = 1;
        x->point++;
    } else {
        x->d[x->n - 1]++;
    }
}

static char digit_at(const struct decimal *x, long i)
{
    return i >= 0 && i < x->n ? x->d[i] : '0';
}

/* Emits sign, the digits and the exponent of a %e or %f conversion. */
static void decimal_field(struct out *o, const struct spec *s, const char *sign,
                          const struct decimal *x, int exponential, long frac)
{
    char tail[16] = "";
    long ipart = exponential ? 1 : x->point > 0 ? x->point : 1;
    long first = exponential ? 0 : x->point > 0 ? 0 : x->point - 1;
    int dot = frac > 0 || (s->flags & ALT);
    long len, pad;

    if (exponential) {
        int e = x->n ? x->point - 1 : 0, a = e < 0 ? -e : e, i = 0, div = 1;

        tail[i++] = (s->conv == 'E' || s->conv == 'G') ? 'E' : 'e';
        tail[i++] = e < 0 ? '-' : '+';
        while (div * 10 <= a || div < 10)
            div *= 10;
        for (; div > 0; div /= 10)
            tail[i++] = (char)('0' + a / div % 10);
    }
    len = (long)strlen(sign) + ipart + dot + frac + (long)strlen(tail);
    pad = s->width - len;
    if (!(s->flags & (LEFT | ZERO)))
        repeat(o, ' ', pad);
    put(o, sign, strlen(sign));
    if (!(s->flags & LEFT) && (s->flags & ZERO))
        repeat(o, '0', pad);
    for (long i = 0; i < ipart; i++) {
        char c = digit_at(x, first + i);

        put(o, &c, 1);
    }
    if (dot)
        put(o, ".", 1);
    for (long i = 0; i < frac; i++) {
        char c = digit_at(x, first + ipart + i);

        put(o, &c, 1);
    }
    put(o, tail, strlen(tail));
    if (s->flags & LEFT)
        repeat(o, ' ', pad);
}

static void hex_float(struct out *o, const struct spec *s, const char *sign, long double v)
{
    int upper = s->conv == 'A', exp = 0, digits, prec = s->prec, lead;
    const char *set = upper ? "0123456789ABCDEF" : "0123456789abcdef";
    char prefix[4], body[64], *p = body;
    uint64_t frac;

    /* split into a leading hex digit and `digits` fraction digits (top of frac) */
    if (s->length == 'L') {
        uint64_t m = v ? (uint64_t)ldexpl(frexpl(v, &exp), 64) : 0;

        exp = v ? exp - 4 : 0;
        lead = (int)(m >> 60);
        frac = m << 4;
        digits = 15;
    } else {
        double d = (double)v;
        uint64_t bits;

        memcpy(&bits, &d, sizeof bits);
        exp = (int)(bits >> 52 & 0x7ff);
        frac = bits << 12;
        lead = exp != 0;
        exp = d == 0 ? 0 : exp ? exp - 1023 : -1022;
        digits = 13;
    }
    if (prec < 0) {
        prec = digits;
        while (prec > 0 && ((frac >> (64 - 4 * prec)) & 15) == 0)
            prec--;
    } else if (prec < digits) {
        uint64_t rest = prec ? frac << (4 * prec) : frac;
        uint64_t unit = prec ? 1ULL << (64 - 4 * prec) : 0;
        int odd = prec ? (int)((frac >> (64 - 4 * prec)) & 1) : lead & 1;

        frac = prec ? frac & ~(unit - 1) : 0;
        if (rest > (1ULL << 63) || (rest == (1ULL << 63) && odd)) {
            if (prec == 0)
                lead++;
            else if ((frac += unit) == 0)
                lead++;
            if (lead == 16) {
                lead = 1;
                exp += 4;
            }
        }
    }
    *p++ = set[lead];
    if (prec > 0 || (s->flags & ALT))
        *p++ = '.';
    int shown = prec < digits ? prec : digits;
    for (int i = 1; i <= shown; i++)
        *p++ = set[(frac >> (64 - 4 * i)) & 15];
    char tail[12];
    int t = 0, a = exp < 0 ? -exp : exp, div = 1;
    tail[t++] = upper ? 'P' : 'p';
    tail[t++] = exp < 0 ? '-' : '+';
    while (div * 10 <= a)
        div *= 10;
    for (; div > 0; div /= 10)
        tail[t++] = (char)('0' + a / div % 10);
    memcpy(p, tail, (size_t)t);
    p += t;
    strcpy(prefix, sign);
    strcat(prefix, upper ? "0X" : "0x");
    field(o, s, prefix, 0, body, (size_t)(p - body), 1);
}

static void floating(struct out *o, const struct spec *s, long double v)
{
    int upper = s->conv >= 'A' && s->conv <= 'Z';
    const char *sign = signbit(v) ? "-" : (s->flags & PLUS) ? "+" : (s->flags & SPACE) ? " " : "";
    char conv = (char)(s->conv | 32);
    long prec = s->prec < 0 ? 6 : s->prec;
    struct decimal *x;

    v = fabsl(v);
    if (!isfinite(v)) {
        const char *word = isnan(v) ? (upper ? "NAN" : "nan") : (upper ? "INF" : "inf");

        field(o, s, sign, 0, word, 3, 0);
        return;
    }
    if (conv == 'a') {
        hex_float(o, s, sign, v);
        return;
    }
    x = malloc(sizeof *x);
    if (x == NULL) {
        o->failed = 1;
        return;
    }
    expand(v, x);
    if (conv == 'f') {
        round_to(x, x->point + prec);
        decimal_field(o, s, sign, x, 0, prec);
    } else if (conv == 'e') {
        round_to(x, prec + 1);
        decimal_field(o, s, sign, x, 1, prec);
    } else {
        long p = prec == 0 ? 1 : prec, e, frac;
        int exponential;

        round_to(x, p);
        e = x->n ? x->point - 1 : 0;
        exponential = e < -4 || e >= p;
        frac = exponential ? p - 1 : p - 1 - e;
        if (!(s->flags & ALT)) {            /* drop trailing zeros */
            long base = exponential ? 1 : x->n ? x->point : 1;

            while (frac > 0 && digit_at(x, base + frac - 1) == '0')
                frac--;
        }
        decimal_field(o, s, sign, x, exponential, frac);
    }
    free(x);
}

/* ---- parsing the format ---- */

static const char *number(const char *p, int *out)
{
    long v = 0;

    for (; *p >= '0' && *p <= '9'; p++)
        if (v <= INT_MAX)
            v = v * 10 + (*p - '0');
    *out = v > INT_MAX ? INT_MAX : (int)v;
    return p;
}

/* Parses the text after '%'. `next` numbers unpositioned arguments. */
static const char *parse(const char *p, struct spec *s, int *next)
{
    int n;
    const char *q;

    memset(s, 0, sizeof *s);
    s->prec = -1;
    q = number(p, &n);
    if (q != p && *q == '$') {
        s->value_arg = n;
        p = q + 1;
    }
    for (;; p++) {
        if (*p == '-') s->flags |= LEFT;
        else if (*p == '+') s->flags |= PLUS;
        else if (*p == ' ') s->flags |= SPACE;
        else if (*p == '#') s->flags |= ALT;
        else if (*p == '0') s->flags |= ZERO;
        else if (*p != '\'') break;         /* no grouping in the C locale */
    }
    if (*p == '*') {
        q = number(++p, &n);
        if (q != p && *q == '$') {
            s->width_arg = n;
            p = q + 1;
        } else {
            s->width_arg = (*next)++;
        }
    } else {
        p = number(p, &s->width);
    }
    if (*p == '.') {
        if (*++p == '*') {
            q = number(++p, &n);
            if (q != p && *q == '$') {
                s->prec_arg = n;
                p = q + 1;
            } else {
                s->prec_arg = (*next)++;
            }
        } else {
            p = number(p, &s->prec);
        }
    }
    if (*p != '\0' && strchr("hljztL", *p) != NULL) {
        s->length = *p++;
        if (s->length == 'h' && *p == 'h') { s->length = 'H'; p++; }
        else if (s->length == 'l' && *p == 'l') { s->length = 'q'; p++; }
    }
    s->conv = *p;
    if (s->conv == 'C') { s->conv = 'c'; s->length = 'l'; }
    if (s->conv == 'S') { s->conv = 's'; s->length = 'l'; }
    if (s->conv != '%' && s->conv != '\0' && !s->value_arg)
        s->value_arg = (*next)++;
    return *p != '\0' ? p + 1 : p;
}

static enum type type_of(const struct spec *s)
{
    switch (s->conv) {
    case 'd': case 'i': case 'u': case 'o': case 'x': case 'X':
        switch (s->length) {
        case 'l': return T_LONG;
        case 'q': return T_LLONG;
        case 'j': return T_IMAX;
        case 'z': return T_SIZE;
        case 't': return T_PTRDIFF;
        default: return T_INT;
        }
    case 'f': case 'F': case 'e': case 'E': case 'g': case 'G': case 'a': case 'A':
        return s->length == 'L' ? T_LDOUBLE : T_DOUBLE;
    case 'c': return s->length == 'l' ? T_WINT : T_INT;
    case 's': case 'p': case 'n': return T_PTR;
    default: return T_NONE;
    }
}

static void fetch(union value *v, enum type t, va_list *ap)
{
    switch (t) {
    case T_INT: v->u = (uintmax_t)va_arg(*ap, int); break;
    case T_LONG: v->u = (uintmax_t)va_arg(*ap, long); break;
    case T_LLONG: v->u = (uintmax_t)va_arg(*ap, long long); break;
    case T_IMAX: v->u = (uintmax_t)va_arg(*ap, intmax_t); break;
    case T_SIZE: v->u = va_arg(*ap, size_t); break;
    case T_PTRDIFF: v->u = (uintmax_t)va_arg(*ap, ptrdiff_t); break;
    case T_DOUBLE: v->f = va_arg(*ap, double); break;
    case T_LDOUBLE: v->f = va_arg(*ap, long double); break;
    case T_PTR: v->p = va_arg(*ap, void *); break;
    case T_WINT: v->u = va_arg(*ap, wint_t); break;
    case T_NONE: break;
    }
}

#define MAX_ARGS 64

static void convert(struct out *o, struct spec *s, union value *v)
{
    switch (s->conv) {
    case 'd': case 'i': case 'u': case 'o': case 'x': case 'X':
        integer(o, s, v->u);
        break;
    case 'p':
        if (v->p == NULL) {
            field(o, s, "", 0, "(nil)", 5, 0);
        } else {
            s->length = 'l';
            integer(o, s, (uintptr_t)v->p);
        }
        break;
    case 'c': {
        char c = (char)v->u;

        if (s->length == 'l' && v->u > 255) {
            errno = EILSEQ;
            o->failed = 1;
            break;
        }
        field(o, s, "", 0, &c, 1, 0);
        break;
    }
    case 's':
        if (s->length == 'l' && v->p != NULL) {
            const wchar_t *w = v->p;
            size_t len = 0;

            while ((s->prec < 0 || len < (size_t)s->prec) && w[len] != 0) {
                if (w[len] < 0 || w[len] > 255) {
                    errno = EILSEQ;
                    o->failed = 1;
                    return;
                }
                len++;
            }
            if (!(s->flags & LEFT))
                repeat(o, ' ', s->width - (long)len);
            for (size_t i = 0; i < len; i++) {
                char c = (char)w[i];

                put(o, &c, 1);
            }
            if (s->flags & LEFT)
                repeat(o, ' ', s->width - (long)len);
        } else {
            const char *str = v->p ? v->p : "(null)";
            size_t len = s->prec < 0 ? strlen(str) : strnlen(str, (size_t)s->prec);

            field(o, s, "", 0, str, len, 0);
        }
        break;
    case 'n':
        switch (s->length) {
        case 'H': *(signed char *)v->p = (signed char)o->total; break;
        case 'h': *(short *)v->p = (short)o->total; break;
        case 'l': *(long *)v->p = (long)o->total; break;
        case 'q': *(long long *)v->p = (long long)o->total; break;
        case 'j': *(intmax_t *)v->p = (intmax_t)o->total; break;
        case 'z': case 't': *(ptrdiff_t *)v->p = (ptrdiff_t)o->total; break;
        default: *(int *)v->p = (int)o->total; break;
        }
        break;
    case 'f': case 'F': case 'e': case 'E': case 'g': case 'G': case 'a': case 'A':
        floating(o, s, v->f);
        break;
    }
}

int px_format(px_sink sink, void *ctx, const char *fmt, va_list args)
{
    struct out o = {sink, ctx, 0, 0};
    enum type types[MAX_ARGS + 1] = {T_NONE};
    union value values[MAX_ARGS + 1], none = {0};
    int positional = strchr(fmt, '$') != NULL, next = 1, highest = 0;
    struct spec s;
    va_list ap;

    va_copy(ap, args);
    if (positional) {                       /* first pass: the type of each argument */
        for (const char *p = fmt; (p = strchr(p, '%')) != NULL;) {
            p = parse(p + 1, &s, &next);
            int at[3] = {s.width_arg, s.prec_arg, s.value_arg};

            for (int i = 0; i < 3; i++) {
                if (at[i] > MAX_ARGS) {
                    errno = EINVAL;
                    va_end(ap);
                    return -1;
                }
                if (at[i] > 0) {
                    types[at[i]] = i < 2 ? T_INT : type_of(&s);
                    if (at[i] > highest)
                        highest = at[i];
                }
            }
        }
        for (int i = 1; i <= highest; i++)
            fetch(&values[i], types[i] == T_NONE ? T_INT : types[i], &ap);
        next = 1;
    }
    while (*fmt != '\0') {
        const char *pct = strchr(fmt, '%');
        union value v = none;

        if (pct == NULL) {
            put(&o, fmt, strlen(fmt));
            break;
        }
        put(&o, fmt, (size_t)(pct - fmt));
        fmt = parse(pct + 1, &s, &next);
        if (s.conv == '%') {
            put(&o, "%", 1);
            continue;
        }
        if (s.width_arg) {
            union value w = none;

            if (positional) w = values[s.width_arg]; else fetch(&w, T_INT, &ap);
            s.width = (int)w.u;
            if (s.width < 0) {
                s.flags |= LEFT;
                s.width = s.width == INT_MIN ? INT_MAX : -s.width;
            }
        }
        if (s.prec_arg) {
            union value w = none;

            if (positional) w = values[s.prec_arg]; else fetch(&w, T_INT, &ap);
            s.prec = (int)w.u < 0 ? -1 : (int)w.u;
        }
        if (type_of(&s) == T_NONE) {
            put(&o, pct, (size_t)(fmt - pct));
            continue;
        }
        if (positional) v = values[s.value_arg]; else fetch(&v, type_of(&s), &ap);
        convert(&o, &s, &v);
    }
    va_end(ap);
    if (o.total > INT_MAX) {
        errno = EOVERFLOW;
        return -1;
    }
    return o.failed ? -1 : (int)o.total;
}
