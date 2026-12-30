/* Trigonometric and hyperbolic functions. */
#include <math.h>
#include <pthread.h>
#include <string.h>
#include "core.h"

/* ---- 2/pi to enough bits to reduce any long double (Payne-Hanek) ---- */

#define LIMBS 523                   /* 32-bit limbs after the binary point */

/* Fixed point, limb 0 is the integer part, big-endian order. */
typedef uint32_t fixed[LIMBS + 1];

static uint32_t two_over_pi[LIMBS];
static pthread_once_t once = PTHREAD_ONCE_INIT;

static void small_divide(fixed out, const fixed a, uint32_t d)
{
    uint64_t rem = 0;

    for (int i = 0; i <= LIMBS; i++) {
        uint64_t cur = rem << 32 | a[i];

        out[i] = (uint32_t)(cur / d);
        rem = cur % d;
    }
}

static void add_sub(fixed a, const fixed b, int sign)
{
    int64_t carry = 0;

    for (int i = LIMBS; i >= 0; i--) {
        int64_t v = (int64_t)a[i] + (sign > 0 ? (int64_t)b[i] : -(int64_t)b[i]) + carry;

        a[i] = (uint32_t)v;
        carry = v >> 32;
    }
}

/* out += sign * k * atan(1/x) */
static void arctan(fixed out, uint32_t k, uint32_t x, int sign)
{
    fixed power = {0}, term;
    int nonzero = 1;

    power[0] = k;
    small_divide(power, power, x);
    for (uint32_t n = 1; nonzero; n += 2) {
        small_divide(term, power, n);
        add_sub(out, term, (n / 2) % 2 ? -sign : sign);
        small_divide(power, power, x * x);
        nonzero = 0;
        for (int i = 0; i <= LIMBS && !nonzero; i++)
            nonzero = power[i] != 0;
    }
}

static void compute(void)
{
    fixed pi = {0}, rem = {0};

    arctan(pi, 16, 5, 1);           /* Machin: pi = 16 atan(1/5) - 4 atan(1/239) */
    arctan(pi, 4, 239, -1);
    rem[0] = 2;
    for (int i = 0; i < LIMBS * 32; i++) {      /* long division 2 / pi */
        int ge = 1;

        add_sub(rem, rem, 1);
        for (int j = 0; j <= LIMBS; j++)
            if (rem[j] != pi[j]) {
                ge = rem[j] > pi[j];
                break;
            }
        if (ge) {
            add_sub(rem, pi, -1);
            two_over_pi[i / 32] |= 0x80000000u >> (i % 32);
        }
    }
}

#define PIO2Q 1.57079632679489661923132169163975144Q
#define PIO2_HI ((long double)1.57079632679489661923132169163975144Q)
#define PIO2_LO ((long double)(PIO2Q - (__float128)(long double)PIO2Q))

/* |x| = n * pi/2 + (*r + *tail), returning n mod 4. */
static int reduce(long double x, long double *r, long double *tail)
{
    uint64_t m;
    int e, start, quadrant, negative;
    uint32_t product[10] = {0};
    unsigned __int128 frac;

    *tail = 0;
    if (x <= 0.785398163397448309615660845819875721L) {
        *r = x;
        return 0;
    }
    pthread_once(&once, compute);
    m = (uint64_t)px_k_scalb(px_k_frexp(x, &e), 64);
    e -= 64;                                    /* x = m * 2^e */
    /* limbs of 2/pi that only contribute multiples of 4 are skipped */
    start = e > 2 ? (e - 2) / 32 : 0;
    for (int i = 7; i >= 0; i--) {              /* product = m * window */
        unsigned __int128 v = (unsigned __int128)m
            * (start + i < LIMBS ? two_over_pi[start + i] : 0) + product[i + 2];

        product[i + 2] = (uint32_t)v;
        v >>= 32;
        for (int k = i + 1; k >= 0 && v != 0; k--) {
            v += product[k];
            product[k] = (uint32_t)v;
            v >>= 32;
        }
    }
    /* limb k of the product has weight 2^(e - 32 * (start + k - 1)) */
    int point = e - 32 * start + 32;            /* weight of product[0]'s lowest bit */
    int skip = point + 32 - 2;                  /* leading bits above 2^1 */
    unsigned char bit[320];
#define BIT(j) ((j) < 0 || (j) >= 320 ? 0 : bit[j])    /* above the product: zeros */

    for (int i = 0; i < 320; i++)
        bit[i] = (product[i / 32] >> (31 - i % 32)) & 1;
    quadrant = BIT(skip) << 1 | BIT(skip + 1);
    int at = skip + 2, zeros = 0, ones = BIT(at);
    negative = ones;
    while (at + zeros < 319 && BIT(at + zeros) == ones)
        zeros++;
    frac = 0;
    for (int i = 0; i < 128; i++) {
        int b = BIT(at + zeros + i);

        frac = frac << 1 | (unsigned)(b ^ negative);
    }
    if (negative) {                             /* nearest quadrant is the next one */
        quadrant = (quadrant + 1) & 3;
    }
    long double fh = px_k_scalb((long double)(uint64_t)(frac >> 64), -64 - zeros);
    long double fl = px_k_scalb((long double)(uint64_t)frac, -128 - zeros);
    long double hi = fh * PIO2_HI;
    long double lo = __builtin_fmal(fh, PIO2_HI, -hi) + fh * PIO2_LO + fl * PIO2_HI;

    if (negative) {
        hi = -hi;
        lo = -lo;
    }
    *r = hi + lo;
    *tail = (hi - *r) + lo;
    return quadrant;
}

/* sin and cos on [-pi/4, pi/4], by their Taylor series */
static long double kernel_sin(long double r, long double tail)
{
    long double r2 = r * r, term = r, t[16], sum = 0;
    int n = 0;

    for (int k = 2; k <= 26; k += 2) {
        term *= -r2 / ((long double)k * (k + 1));
        t[n++] = term;
    }
    while (n > 0)
        sum += t[--n];
    return r + (sum + tail * (1 - r2 / 2));
}

static long double kernel_cos(long double r, long double tail)
{
    long double r2 = r * r, term = 1, t[16], sum = 0;
    int n = 0;

    for (int k = 1; k <= 25; k += 2) {
        term *= -r2 / ((long double)k * (k + 1));
        t[n++] = term;
    }
    while (n > 0)
        sum += t[--n];
    return 1 + (sum - r * tail);
}

static long double circular(long double x, int shift)
{
    long double r, tail, v;
    int q = reduce(fabsl(x), &r, &tail);

    q = (q + shift) & 3;
    v = (q & 1) ? kernel_cos(r, tail) : kernel_sin(r, tail);
    return (q & 2) ? -v : v;
}

long double px_k_sin(long double x)
{
    if (x == 0 || isnan(x))
        return x;
    if (isinf(x))
        return x - x;
    return signbit(x) ? -circular(x, 0) : circular(x, 0);
}

long double px_k_cos(long double x)
{
    if (isnan(x))
        return x;
    if (isinf(x))
        return x - x;
    return circular(x, 1);
}

long double px_k_tan(long double x)
{
    long double r, tail, s, c, v;
    int q;

    if (x == 0 || isnan(x))
        return x;
    if (isinf(x))
        return x - x;
    q = reduce(fabsl(x), &r, &tail);
    s = kernel_sin(r, tail);
    c = kernel_cos(r, tail);
    v = (q & 1) ? -c / s : s / c;
    return signbit(x) ? -v : v;
}

long double px_k_atan2(long double y, long double x)
{
    long double r;

    __asm__ ("fpatan" : "=t"(r) : "0"(x), "u"(y) : "st(1)");
    return r;
}

long double px_k_atan(long double x)
{
    return px_k_atan2(x, 1);
}

long double px_k_asin(long double x)
{
    if (fabsl(x) > 1)
        return (x - x) / (x - x);
    return px_k_atan2(x, px_k_sqrt((1 - x) * (1 + x)));
}

long double px_k_acos(long double x)
{
    if (fabsl(x) > 1)
        return (x - x) / (x - x);
    return px_k_atan2(px_k_sqrt((1 - x) * (1 + x)), x);
}

long double px_k_sinh(long double x)
{
    long double a = fabsl(x), v;

    if (x == 0 || !isfinite(x))
        return x;
    if (a < 40) {
        long double e = px_k_expm1(a);

        v = (e + e / (e + 1)) / 2;
    } else {
        v = a < 11356 ? px_k_exp(a) / 2 : px_k_exp(a - PX_LN2);
    }
    return copysignl(v, x);
}

long double px_k_cosh(long double x)
{
    long double a = fabsl(x), e;

    if (isnan(x))
        return x;
    if (a < 40) {
        e = px_k_exp(a);
        return (e + 1 / e) / 2;
    }
    return a < 11356 ? px_k_exp(a) / 2 : px_k_exp(a - PX_LN2);
}

long double px_k_tanh(long double x)
{
    long double a = fabsl(x), e;

    if (x == 0 || isnan(x))
        return x;
    if (a > 40)
        return copysignl(1, x);
    e = px_k_expm1(2 * a);
    return copysignl(e / (e + 2), x);
}

long double px_k_asinh(long double x)
{
    long double a = fabsl(x), v;

    if (x == 0 || !isfinite(x))
        return x;
    if (a > 0x1p40L)
        v = px_k_log(a) + PX_LN2;
    else
        v = px_k_log1p(a + a * a / (1 + px_k_sqrt(1 + a * a)));
    return copysignl(v, x);
}

long double px_k_acosh(long double x)
{
    if (x < 1)
        return (x - x) / (x - x);
    if (x > 0x1p40L)
        return px_k_log(x) + PX_LN2;
    return px_k_log1p(x - 1 + px_k_sqrt((x - 1) * (x + 1)));
}

long double px_k_atanh(long double x)
{
    long double a = fabsl(x);

    if (x == 0 || isnan(x))
        return x;
    if (a > 1)
        return (x - x) / (x - x);
    return copysignl(px_k_log1p(2 * a / (1 - a)) / 2, x);
}
