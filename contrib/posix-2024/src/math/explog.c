/* Exponentials, logarithms and powers. */
#include <math.h>
#include "core.h"

/* ln 2 split so that k * LN2_HI is exact */
#define LN2Q 0.693147180559945309417232121458176568Q
#define LN2_HI ((long double)(float)0.693147180559945309417232121458176568Q)
#define LN2_LO ((long double)(LN2Q - (__float128)(float)LN2Q))

/* exp(r) - 1 for |r| <= 0.4 */
static long double series(long double r)
{
    long double sum = 0, term = 1;
    long double terms[24];
    int n = 0;

    while (n < 23) {
        term *= r / ++n;
        terms[n] = term;
    }
    for (; n > 0; n--)              /* smallest first */
        sum += terms[n];
    return sum;
}

/* exp(x + lo), lo being a small correction */
static long double exp_pair(long double x, long double lo)
{
    long double k, r;

    if (isnan(x))
        return x;
    if (x > 11400)
        return HUGE_VALL * 1;
    if (x < -11500)
        return 0;
    k = px_k_rint(x / PX_LN2);
    r = (x - k * LN2_HI) - k * LN2_LO + lo;
    return px_k_scalb(1 + series(r), (long)k);
}

long double px_k_exp(long double x)
{
    return exp_pair(x, 0);
}

long double px_k_exp2(long double x)
{
    long double k;

    if (isnan(x))
        return x;
    if (x > 16400)
        return HUGE_VALL;
    if (x < -16500)
        return 0;
    k = px_k_rint(x);
    return px_k_scalb(1 + series((x - k) * PX_LN2), (long)k);
}

long double px_k_expm1(long double x)
{
    if (isnan(x) || x == 0)
        return x;
    if (fabsl(x) <= 0.4L)
        return series(x);
    return px_k_exp(x) - 1;
}

/* 2 * atanh(t) - 2t */
static long double atanh_tail(long double t)
{
    long double t2 = t * t, sum = 0;

    for (int n = 39; n >= 3; n -= 2)
        sum = (sum + 1.0L / n) * t2;
    return 2 * t * sum;
}

/* Splits x into 2^e * m with m in [sqrt(1/2), sqrt 2). */
static long double mantissa(long double x, int *e)
{
    long double m = px_k_frexp(x, e);

    if (m < 0.707106781186547524400844362104849039L) {
        m *= 2;
        --*e;
    }
    return m;
}

/* Handles the arguments for which no logarithm can be computed. */
static int special(long double x, long double *out)
{
    if (isnan(x) || x == HUGE_VALL)
        *out = x;
    else if (x < 0)
        *out = (x - x) / (x - x);
    else if (x == 0)
        *out = -1 / fabsl(x);
    else
        return 0;
    return 1;
}

static long double log_mantissa(long double m)
{
    long double t = (m - 1) / (m + 1);

    return 2 * t + atanh_tail(t);
}

long double px_k_log(long double x)
{
    long double s;
    int e;

    if (special(x, &s))
        return s;
    x = mantissa(x, &e);
    return e * LN2_HI + (e * LN2_LO + log_mantissa(x));
}

long double px_k_log2(long double x)
{
    long double s;
    int e;

    if (special(x, &s))
        return s;
    x = mantissa(x, &e);
    return e + log_mantissa(x) / PX_LN2;
}

long double px_k_log10(long double x)
{
    long double s;

    if (special(x, &s))
        return s;
    return px_k_log(x) / PX_LN10;
}

long double px_k_log1p(long double x)
{
    if (isnan(x) || x == 0)
        return x;
    if (fabsl(x) < 0.29L) {
        long double t = x / (2 + x);

        return 2 * t + atanh_tail(t);
    }
    return px_k_log(1 + x);
}

/* Error-free product: a * b = *hi + *lo. */
static void two_prod(long double a, long double b, long double *hi, long double *lo)
{
    long double c = 0x1p32L + 1, ah, al, bh, bl, t;

    t = c * a;
    ah = t - (t - a);
    al = a - ah;
    t = c * b;
    bh = t - (t - b);
    bl = b - bh;
    *hi = a * b;
    *lo = ((ah * bh - *hi) + ah * bl + al * bh) + al * bl;
}

/* log of a positive finite x as an unevaluated sum, about 70 bits accurate. */
static void log_pair(long double x, long double *hi, long double *lo)
{
    long double m, f, s, sl, t, tl, p, pl, a, b, sum;
    int e;

    m = mantissa(x, &e);
    f = m - 1;                              /* exact */
    s = m + 1;
    sl = m - (s - 1);
    t = f / s;
    two_prod(t, s, &p, &pl);
    tl = ((f - p) - pl - t * sl) / s;
    a = e * LN2_HI;                         /* exact */
    b = 2 * t;
    sum = a + b;
    *lo = fabsl(a) >= fabsl(b) ? (a - sum) + b : (b - sum) + a;
    *lo += 2 * tl + atanh_tail(t) + e * LN2_LO;
    *hi = sum + *lo;
    *lo = (sum - *hi) + *lo;
}

static int odd_integer(long double y)
{
    return isfinite(y) && px_k_trunc(y) == y && px_k_fmod(y, 2) != 0;
}

long double px_k_pow(long double x, long double y)
{
    long double lh, ll, ph, pl, sign = 1, ax = fabsl(x);

    if (y == 0 || x == 1)
        return 1;
    if (isnan(x) || isnan(y))
        return x + y;
    if (isinf(y)) {
        if (ax == 1)
            return 1;
        return (ax > 1) == (y > 0) ? HUGE_VALL : 0;
    }
    if (x == 0 || isinf(x)) {
        long double r = (x == 0) == (y > 0) ? 0 : HUGE_VALL;

        if (x == 0 && y < 0)
            r = 1 / ax;                     /* raises divide-by-zero */
        return odd_integer(y) && signbit(x) ? -r : r;
    }
    if (x < 0) {
        if (px_k_trunc(y) != y)
            return (x - x) / (x - x);
        if (odd_integer(y))
            sign = -1;
    }
    if (fabsl(y) > 0x1p70L)                 /* far past overflow or underflow */
        return ax == 1 ? sign : (ax > 1) == (y > 0) ? sign * HUGE_VALL : sign * 0.0L;
    log_pair(ax, &lh, &ll);
    two_prod(lh, y, &ph, &pl);
    pl += ll * y;
    return sign * exp_pair(ph, pl);
}

long double px_k_cbrt(long double x)
{
    long double y;
    int e, third;

    if (x == 0 || !isfinite(x))
        return x;
    y = px_k_frexp(fabsl(x), &e);
    third = e / 3;
    y = px_k_scalb(y, e - 3 * third);       /* y in [0.125, 4) */
    long double r = px_k_exp(px_k_log(y) / 3);
    r -= (r - y / (r * r)) / 3;             /* one Newton step */
    return copysignl(px_k_scalb(r, third), x);
}

long double px_k_hypot(long double x, long double y)
{
    long double a = fabsl(x), b = fabsl(y), t;
    int e;

    if (isinf(a) || isinf(b))
        return HUGE_VALL;
    if (isnan(a) || isnan(b))
        return a + b;
    if (a < b) {
        t = a;
        a = b;
        b = t;
    }
    if (b == 0)
        return a;
    px_k_frexp(a, &e);
    a = px_k_scalb(a, -e);
    b = px_k_scalb(b, -e);
    return px_k_scalb(px_k_sqrt(a * a + b * b), e);
}
