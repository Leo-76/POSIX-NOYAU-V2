/* fparse - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdint.h>
#include <string.h>
#include <strings.h>
#include "fparse.h"

#define WORDS 2200          /* enough for every case kept by the limits below */
#define MAX_DIGITS 12000    /* longer inputs only matter through `sticky` */
#define MAX_DEC 5000        /* beyond this: certain overflow or underflow */

struct big {
    int n;
    uint32_t w[WORDS];
};

static void mul_add(struct big *a, uint32_t m, uint32_t add)
{
    uint64_t carry = add;

    for (int i = 0; i < a->n; i++) {
        carry += (uint64_t)a->w[i] * m;
        a->w[i] = (uint32_t)carry;
        carry >>= 32;
    }
    if (carry != 0)
        a->w[a->n++] = (uint32_t)carry;
}

static long bits(const struct big *a)
{
    if (a->n == 0)
        return 0;
    return 32L * a->n - __builtin_clz(a->w[a->n - 1]);
}

static void shift_left(struct big *a, long k)
{
    int words = (int)(k / 32), rest = (int)(k % 32);

    if (a->n == 0 || k == 0)
        return;
    a->w[a->n + words] = 0;
    for (int i = a->n - 1; i >= 0; i--) {
        uint64_t v = (uint64_t)a->w[i] << rest;

        a->w[i + words + 1] |= (uint32_t)(v >> 32);
        a->w[i + words] = (uint32_t)v;
    }
    memset(a->w, 0, (size_t)words * sizeof a->w[0]);
    a->n += words + 1;
    if (a->w[a->n - 1] == 0)
        a->n--;
}

static void shift_right1(struct big *a)
{
    for (int i = 0; i < a->n; i++)
        a->w[i] = (a->w[i] >> 1) | (i + 1 < a->n ? a->w[i + 1] << 31 : 0);
    if (a->n > 0 && a->w[a->n - 1] == 0)
        a->n--;
}

static int compare(const struct big *a, const struct big *b)
{
    if (a->n != b->n)
        return a->n < b->n ? -1 : 1;
    for (int i = a->n - 1; i >= 0; i--)
        if (a->w[i] != b->w[i])
            return a->w[i] < b->w[i] ? -1 : 1;
    return 0;
}

static void subtract(struct big *a, const struct big *b)
{
    int64_t borrow = 0;

    for (int i = 0; i < a->n; i++) {
        int64_t v = (int64_t)a->w[i] - (i < b->n ? b->w[i] : 0) - borrow;

        borrow = v < 0;
        a->w[i] = (uint32_t)v;
    }
    while (a->n > 0 && a->w[a->n - 1] == 0)
        a->n--;
}

/* floor(num / den), known to fit in 65 bits; num is left holding the remainder. */
static unsigned __int128 divide(struct big *num, const struct big *den)
{
    unsigned __int128 q = 0;
    long top = bits(num) - bits(den);
    struct big d = *den;

    if (top < 0)
        return 0;
    shift_left(&d, top);
    for (long i = top; i >= 0; i--) {
        if (compare(num, &d) >= 0) {
            subtract(num, &d);
            q |= (unsigned __int128)1 << i;
        }
        shift_right1(&d);
    }
    return q;
}

/* Rounds num / den * 2^exp2 to the target format. */
static long double convert(struct big *num, struct big *den, long exp2, int sticky,
                           int p, int min_exp, int max_exp)
{
    long e = bits(num) - bits(den) - p;
    long e_min = (long)min_exp - p;        /* exponent of the smallest subnormal */
    struct big rem, d;
    unsigned __int128 q;
    int half;

    for (;;) {
        if (e + exp2 < e_min)
            e = e_min - exp2;
        rem = *num;
        d = *den;
        if (e < 0)
            shift_left(&rem, -e);
        else
            shift_left(&d, e);
        q = divide(&rem, &d);
        if ((q >> p) == 0)
            break;
        e++;
    }
    shift_left(&rem, 1);
    half = compare(&rem, &d);
    if (half > 0 || (half == 0 && (sticky || (q & 1))))
        q++;
    if ((q >> p) != 0) {
        q >>= 1;
        e++;
    }
    if (q == 0) {
        errno = ERANGE;
        return 0.0L;
    }
    if (e + exp2 + p > max_exp && (q >> (p - 1)) != 0) {
        errno = ERANGE;
        return HUGE_VALL;
    }
    if ((q >> (p - 1)) == 0 && (rem.n != 0 || sticky))
        errno = ERANGE;                    /* inexact subnormal */
    return ldexpl((long double)(uint64_t)q, (int)(e + exp2));
}

static int digit(char c, int base)
{
    int v = isdigit((unsigned char)c) ? c - '0'
          : isalpha((unsigned char)c) ? tolower((unsigned char)c) - 'a' + 10 : 99;

    return v < base ? v : -1;
}

long double px_parse_float(const char *s, char **end, int mant_dig,
                           int min_exp, int max_exp)
{
    const char *p = s, *q;
    struct big num = {0}, den = {0};
    long scale = 0, exponent = 0, kept = 0, exp2 = 0;
    int negative = 0, base = 10, any = 0, point = 0, sticky = 0;
    int p_bits = mant_dig > 64 ? 64 : mant_dig;
    long double value;

    if (end != NULL)
        *end = (char *)s;
    while (isspace((unsigned char)*p))
        p++;
    if (*p == '+' || *p == '-')
        negative = *p++ == '-';

    if (strncasecmp(p, "inf", 3) == 0) {
        p += strncasecmp(p, "infinity", 8) == 0 ? 8 : 3;
        value = HUGE_VALL;
        goto done;
    }
    if (strncasecmp(p, "nan", 3) == 0) {
        p += 3;
        if (*p == '(') {
            for (q = p + 1; isalnum((unsigned char)*q) || *q == '_'; q++)
                ;
            if (*q == ')')
                p = q + 1;
        }
        value = NAN;
        goto done;
    }
    if (p[0] == '0' && (p[1] == 'x' || p[1] == 'X')
        && (digit(p[2], 16) >= 0 || (p[2] == '.' && digit(p[3], 16) >= 0))) {
        base = 16;
        p += 2;
    }

    for (;; p++) {
        int v;

        if (*p == '.' && !point) {
            point = 1;
            continue;
        }
        v = digit(*p, base);
        if (v < 0)
            break;
        any = 1;
        if (kept == 0 && v == 0) {                      /* leading zero */
            scale -= point;
        } else if (kept < (base == 10 ? MAX_DIGITS : 40)) {
            mul_add(&num, (uint32_t)base, (uint32_t)v);
            kept++;
            scale -= point;
        } else {                                        /* dropped digit */
            sticky |= v != 0;
            scale += !point;
        }
    }
    if (!any)
        return 0.0L;

    if (tolower((unsigned char)*p) == (base == 10 ? 'e' : 'p')) {
        int minus = 0;

        q = p + 1;
        if (*q == '+' || *q == '-')
            minus = *q++ == '-';
        if (isdigit((unsigned char)*q)) {
            for (; isdigit((unsigned char)*q); q++)
                if (exponent < 100000000L)
                    exponent = exponent * 10 + (*q - '0');
            if (minus)
                exponent = -exponent;
            p = q;
        }
    }

    if (num.n == 0) {
        value = 0.0L;
        goto done;
    }
    mul_add(&den, 1, 1);
    if (base == 16) {
        exp2 = exponent + 4 * scale;
        if (exp2 > 100000 || exp2 < -100000) {
            errno = ERANGE;
            value = exp2 > 0 ? HUGE_VALL : 0.0L;
            goto done;
        }
    } else {
        exponent += scale;
        if (exponent + kept > MAX_DEC || exponent + kept < -MAX_DEC) {
            errno = ERANGE;
            value = exponent > 0 ? HUGE_VALL : 0.0L;
            goto done;
        }
        for (long i = 0; i < exponent; i++)
            mul_add(&num, 10, 0);
        for (long i = 0; i > exponent; i--)
            mul_add(&den, 10, 0);
    }
    value = convert(&num, &den, exp2, sticky, p_bits, min_exp, max_exp);

done:
    if (end != NULL)
        *end = (char *)p;
    return negative ? -value : value;
}
