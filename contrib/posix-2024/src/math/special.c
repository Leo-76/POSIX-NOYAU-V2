/* Error, gamma and Bessel functions. */
#include <math.h>
#include <stdlib.h>
#include "core.h"

#define SQRT_PI 1.77245385090551602729816748334114518L

/* exp(-x*x) without losing the rounding error of the square */
static long double gauss(long double x)
{
    long double sq = x * x;

    return px_k_exp(-sq) * px_k_exp(-__builtin_fmal(x, x, -sq));
}

static long double erf_series(long double x)
{
    long double term = x, sum = x, x2 = 2 * x * x;

    for (int n = 1; n < 200 && fabsl(term) > fabsl(sum) * 0x1p-70L; n++) {
        term *= x2 / (2 * n + 1);
        sum += term;
    }
    return 2 / SQRT_PI * gauss(x) * sum;
}

/* continued fraction for erfc, x >= 1 */
static long double erfc_fraction(long double x)
{
    long double d = x;

    for (int n = 400; n >= 1; n--)
        d = x + (n / 2.0L) / d;
    return gauss(x) / (SQRT_PI * d);
}

long double px_k_erf(long double x)
{
    long double a = fabsl(x);

    if (isnan(x) || x == 0)
        return x;
    if (a < 2)
        return erf_series(x);
    return copysignl(a > 10 ? 1 : 1 - erfc_fraction(a), x);
}

long double px_k_erfc(long double x)
{
    if (isnan(x))
        return x;
    if (x < 1)
        return 1 - px_k_erf(x);
    return x > 110 ? 0 : erfc_fraction(x);
}

/* sin(pi * x), exact reduction first */
static long double sin_pi(long double x)
{
    long double r = px_k_fmod(x, 2);

    if (r > 1)
        r -= 2;
    else if (r < -1)
        r += 2;
    if (r > 0.5L)
        r = 1 - r;
    else if (r < -0.5L)
        r = -1 - r;
    return px_k_sin(PX_PI * r);
}

/* log gamma for x >= 20, Stirling's series */
static long double stirling(long double x)
{
    static const long double num[] = {1, -1, 1, -1, 5, -691, 7, -3617, 43867, -174611};
    static const long double den[] = {6, 30, 42, 30, 66, 2730, 6, 510, 798, 330};
    long double x2 = 1 / (x * x), sum = 0;

    for (int n = 10; n >= 1; n--)
        sum = sum * x2 + num[n - 1] / (den[n - 1] * (2 * n) * (2 * n - 1));
    return (x - 0.5L) * px_k_log(x) - x
        + 0.918938533204672741780329736405617640L + sum / x;
}

static long double lgamma_positive(long double x)
{
    long double product = 1;

    while (x < 20) {
        product *= x;
        x += 1;
    }
    return stirling(x) - px_k_log(product);
}

long double px_k_lgamma(long double x, int *sign)
{
    *sign = 1;
    if (isnan(x))
        return x;
    if (isinf(x))
        return HUGE_VALL;
    if (x == 0) {
        *sign = signbit(x) ? -1 : 1;
        return 1 / fabsl(x);
    }
    if (x < 0 && px_k_trunc(x) == x)
        return 1 / (x - x);                 /* pole */
    if (x == 1 || x == 2)
        return 0;
    if (fabsl(x) < 0x1p-70L) {
        *sign = x < 0 ? -1 : 1;
        return -px_k_log(fabsl(x));
    }
    if (x > 0)
        return lgamma_positive(x);
    long double s = sin_pi(x);
    *sign = s < 0 ? -1 : 1;
    return px_k_log(PX_PI / fabsl(s)) - lgamma_positive(1 - x);
}

long double px_k_tgamma(long double x)
{
    int sign;
    long double l;

    if (isnan(x) || x == HUGE_VALL)
        return x;
    if (x == 0)
        return 1 / x;
    if (x < 0 && px_k_trunc(x) == x)
        return (x - x) / (x - x);
    if (px_k_trunc(x) == x && x <= 25) {    /* factorials are exact */
        long double p = 1;

        for (int i = 2; i < (int)x; i++)
            p *= i;
        return p;
    }
    if (x > 2000)
        return HUGE_VALL;
    l = px_k_lgamma(x, &sign);
    return sign * px_k_exp(l);
}

/* ---- Bessel functions ---- */

/* Fills j[0..n] for x > 0 by Miller's downward recurrence; returns the order used. */
static long double *miller(int n, long double x, int *top)
{
    int start = (int)(x + n + 40 + 6 * sqrtl(x + n));
    long double *j, sum = 0;

    start += start & 1;
    j = malloc((size_t)(start + 2) * sizeof *j);
    if (j == NULL)
        return NULL;
    j[start + 1] = 0;
    j[start] = 1e-300L;
    for (int k = start; k > 0; k--) {
        j[k - 1] = 2 * k / x * j[k] - j[k + 1];
        if (fabsl(j[k - 1]) > 1e2000L)          /* rescale the whole sequence */
            for (int i = k - 1; i <= start; i++)
                j[i] *= 1e-2000L;
    }
    for (int k = start; k > 0; k -= 2)
        sum += 2 * j[k];
    sum += j[0];
    for (int k = 0; k <= start; k++)
        j[k] /= sum;
    *top = start;
    return j;
}

/* Hankel's asymptotic expansion, for large x */
static long double asymptotic(int n, long double x, int second)
{
    long double mu = 4.0L * n * n, term = 1, p = 1, q = 0, last = HUGE_VALL;
    long double s = px_k_sin(x), c = px_k_cos(x), cs, sn, r = 0.707106781186547524400844362104849039L;

    for (int k = 1; k < 60; k++) {
        term *= (mu - (2.0L * k - 1) * (2 * k - 1)) / (k * 8 * x);
        if (fabsl(term) > last || term == 0)
            break;
        last = fabsl(term);
        if (k & 1)
            q += (k / 2) % 2 ? -term : term;
        else
            p += (k / 2) % 2 ? -term : term;
    }
    /* chi = x - (n/2 + 1/4) pi, expanded to keep full accuracy */
    cs = (c + s) * r;                           /* cos(x - pi/4) */
    sn = (s - c) * r;
    for (int i = 0; i < (n & 3); i++) {         /* subtract pi/2 per order */
        long double t = cs;

        cs = sn;
        sn = -t;
    }
    return px_k_sqrt(2 / (PX_PI * x)) * (second ? p * sn + q * cs : p * cs - q * sn);
}

static int use_asymptotic(int n, long double x)
{
    return x > 60 && x > (long double)n * n / 2;
}

long double px_k_jn(int n, long double x)
{
    long double *j, v, sign = 1;
    int top;

    if (isnan(x))
        return x;
    if (n < 0) {
        n = -n;
        x = -x;
    }
    if (x < 0) {
        x = -x;
        if (n & 1)
            sign = -1;
    }
    if (isinf(x))
        return sign * 0.0L;
    if (x == 0)
        return n == 0 ? 1 : sign * 0.0L;
    if (x < 0x1p-40L) {                     /* leading term of the series */
        v = 1;
        for (int k = 1; k <= n && v != 0; k++)
            v *= x / (2 * k);
        return sign * v;
    }
    if (use_asymptotic(n, x))
        return sign * asymptotic(n, x, 0);
    if ((long double)n > x + 20000)
        return sign * 0.0L;
    j = miller(n, x, &top);
    if (j == NULL)
        return NAN;
    v = j[n];
    free(j);
    return sign * v;
}

/* Y0 and Y1 from Neumann's series in the J's */
static void y01(long double x, long double *y0, long double *y1)
{
    long double *j, lg, s0 = 0, s1 = 0;
    int top;

    if (use_asymptotic(1, x)) {
        *y0 = asymptotic(0, x, 1);
        *y1 = asymptotic(1, x, 1);
        return;
    }
    j = miller(1, x, &top);
    if (j == NULL) {
        *y0 = *y1 = NAN;
        return;
    }
    lg = px_k_log(x / 2) + PX_GAMMA;
    for (int k = (top - 1) / 2; k >= 1; k--) {
        long double sign = (k & 1) ? -1 : 1;

        s0 += sign * j[2 * k] / k;
        s1 += sign * (2 * k + 1) * j[2 * k + 1] / ((long double)k * (k + 1));
    }
    *y0 = 2 / PX_PI * lg * j[0] - 4 / PX_PI * s0;
    *y1 = 2 / PX_PI * (-j[0] / x + (lg - 1) * j[1] - s1);
    free(j);
}

long double px_k_yn(int n, long double x)
{
    long double a, b, sign = 1;

    if (isnan(x))
        return x;
    if (x < 0)
        return (x - x) / (x - x);
    if (n < 0) {
        n = -n;
        if (n & 1)
            sign = -1;
    }
    if (x == 0)
        return sign * -HUGE_VALL;
    if (isinf(x))
        return 0;
    y01(x, &a, &b);
    if (n == 0)
        return a;
    for (int k = 1; k < n && isfinite(b); k++) {
        long double next = 2 * k / x * b - a;

        a = b;
        b = next;
    }
    return sign * b;
}
