/* Operations whose result is exact or correctly rounded. */
#include <math.h>
#include <string.h>
#include "core.h"

long double px_k_scalb(long double x, long n)
{
    if (n > 40000)
        n = 40000;
    if (n < -40000)
        n = -40000;
    while (n != 0) {
        long step = n > 16000 ? 16000 : n < -16000 ? -16000 : n;
        union px_ld u = {.b = {1ULL << 63, (uint16_t)(16383 + step)}};

        x *= u.f;
        n -= step;
    }
    return x;
}

/* x = result * 2^*e with 0.5 <= |result| < 1. */
long double px_k_frexp(long double x, int *e)
{
    union px_ld u = {.f = x};
    int biased = u.b.se & 0x7fff;

    *e = 0;
    if (x == 0 || biased == 0x7fff)
        return x;
    if (biased == 0) {              /* subnormal */
        u.f = x * 0x1p64L;
        *e = -64;
        biased = u.b.se & 0x7fff;
    }
    *e += biased - 16382;
    u.b.se = (uint16_t)((u.b.se & 0x8000) | 16382);
    return u.f;
}

long double px_k_trunc(long double x)
{
    union px_ld u = {.f = x};
    int e = (u.b.se & 0x7fff) - 16383;

    if (e >= 63)
        return x;                   /* already integral, or not finite */
    if (e < 0) {
        u.b.m = 0;
        u.b.se &= 0x8000;
    } else {
        u.b.m &= ~0ULL << (63 - e);
    }
    return u.f;
}

long double px_k_floor(long double x)
{
    long double t = px_k_trunc(x);

    return t > x ? t - 1 : t;
}

long double px_k_ceil(long double x)
{
    long double t = px_k_trunc(x);

    return t < x ? copysignl(t + 1, x) : t;
}

long double px_k_round(long double x)
{
    long double t = px_k_trunc(x);

    if (fabsl(x - t) >= 0.5L)
        t = copysignl(fabsl(t) + 1, x);
    return t;
}

/* Rounds with the current rounding mode, as the x87 control word selects it. */
long double px_k_rint(long double x)
{
    __asm__ ("frndint" : "+t"(x));
    return x;
}

long double px_k_modf(long double x, long double *ipart)
{
    *ipart = px_k_trunc(x);
    return copysignl(isinf(x) ? 0 : x - *ipart, x);
}

/* |x| mod |y| by binary long division on the mantissas; also the low quotient bits. */
static long double reduce(long double x, long double y, unsigned *quo)
{
    int ex, ey;
    uint64_t mx, my;
    unsigned __int128 r;

    *quo = 0;
    if (x < y)
        return x;
    mx = (uint64_t)px_k_scalb(px_k_frexp(x, &ex), 64);
    my = (uint64_t)px_k_scalb(px_k_frexp(y, &ey), 64);
    r = mx;
    if (r >= my) {
        r -= my;
        *quo = 1;
    }
    for (int i = ex; i > ey; i--) {
        r <<= 1;
        *quo <<= 1;
        if (r >= my) {
            r -= my;
            *quo |= 1;
        }
    }
    return px_k_scalb((long double)(uint64_t)r, (long)ey - 64);
}

long double px_k_fmod(long double x, long double y)
{
    unsigned q;

    if (isnan(x) || isnan(y))
        return x + y;
    if (isinf(x) || y == 0)
        return (x * y) / (x * y);
    if (isinf(y) || x == 0)
        return x;
    return copysignl(reduce(fabsl(x), fabsl(y), &q), x);
}

/* IEEE remainder: the quotient is rounded to the nearest, ties to even. */
long double px_k_remquo(long double x, long double y, int *quo)
{
    long double r, ay = fabsl(y);
    unsigned q;

    *quo = 0;
    if (isnan(x) || isnan(y))
        return x + y;
    if (isinf(x) || y == 0)
        return (x * y) / (x * y);
    if (isinf(y))
        return x;
    r = reduce(fabsl(x), ay, &q);
    if (r > ay - r || (r == ay - r && (q & 1))) {
        r -= ay;
        q++;
    }
    q &= 0x7fffffff;
    *quo = (signbit(x) != signbit(y)) ? -(int)(q & 7) : (int)(q & 7);
    return signbit(x) ? -r : r;
}

long double px_k_sqrt(long double x)
{
    __asm__ ("fsqrt" : "+t"(x));
    return x;
}

/* ---- fused multiply-add on a 256-bit integer ---- */

struct wide {
    uint64_t w[4];
};

static int wide_bits(const struct wide *a)
{
    for (int i = 3; i >= 0; i--)
        if (a->w[i] != 0)
            return 64 * i + 64 - __builtin_clzll(a->w[i]);
    return 0;
}

static struct wide shl(struct wide a, int n)
{
    struct wide r = {{0}};

    for (int i = 3; i >= n / 64; i--) {
        r.w[i] = a.w[i - n / 64] << (n % 64);
        if (n % 64 && i - n / 64 > 0)
            r.w[i] |= a.w[i - n / 64 - 1] >> (64 - n % 64);
    }
    return r;
}

/* Shift right, recording in *sticky whether any 1 bit was lost. */
static struct wide shr(struct wide a, long n, int *sticky)
{
    struct wide r = {{0}};

    if (n <= 0)
        return a;
    if (n >= 256) {
        *sticky |= wide_bits(&a) != 0;
        return r;
    }
    struct wide back;

    for (int i = 0; i + n / 64 < 4; i++) {
        r.w[i] = a.w[i + n / 64] >> (n % 64);
        if (n % 64 && i + n / 64 + 1 < 4)
            r.w[i] |= a.w[i + n / 64 + 1] << (64 - n % 64);
    }
    back = shl(r, (int)n);
    *sticky |= memcmp(&back, &a, sizeof a) != 0;
    return r;
}

static int wide_cmp(const struct wide *a, const struct wide *b)
{
    for (int i = 3; i >= 0; i--)
        if (a->w[i] != b->w[i])
            return a->w[i] < b->w[i] ? -1 : 1;
    return 0;
}

/* x*y+z rounded once (to nearest even) to p bits; emin/emax as in <float.h>. */
long double px_k_fma(long double x, long double y, long double z, int p, int emin, int emax)
{
    int ex, ey, ez, sp, sz, sr, sticky = 0, len;
    long ep, e, drop;
    struct wide a, b, r = {{0}};
    unsigned __int128 prod;
    uint64_t q;

    if (!isfinite(x) || !isfinite(y) || x == 0 || y == 0)
        return x * y + z;
    if (!isfinite(z))
        return z;
    sp = signbit(x) != signbit(y);
    prod = (unsigned __int128)(uint64_t)px_k_scalb(fabsl(px_k_frexp(x, &ex)), 64)
         * (uint64_t)px_k_scalb(fabsl(px_k_frexp(y, &ey)), 64);
    ep = (long)ex + ey - 128;                   /* |x*y| = prod * 2^ep */
    a = (struct wide){{(uint64_t)prod, (uint64_t)(prod >> 64), 0, 0}};
    a = shl(a, 64);
    ep -= 64;
    sz = signbit(z) != 0;       /* signbit may return any non-zero value */
    b = (struct wide){{0}};
    if (z != 0) {
        b.w[0] = (uint64_t)px_k_scalb(fabsl(px_k_frexp(z, &ez)), 64);
        b = shl(b, 190);                        /* |z| = b * 2^(ez - 254) */
        long eb = (long)ez - 254;

        if (eb > ep) {                          /* align both on the larger exponent */
            a = shr(a, eb - ep, &sticky);
            ep = eb;
        } else {
            b = shr(b, ep - eb, &sticky);
        }
    }
    if (sp == sz || z == 0) {
        unsigned __int128 carry = 0;

        for (int i = 0; i < 4; i++) {
            carry += (unsigned __int128)a.w[i] + b.w[i];
            r.w[i] = (uint64_t)carry;
            carry >>= 64;
        }
        sr = sp;
    } else {
        int c = wide_cmp(&a, &b);
        const struct wide *big = c >= 0 ? &a : &b, *small = c >= 0 ? &b : &a;
        uint64_t borrow = 0;

        sr = c >= 0 ? sp : sz;
        for (int i = 0; i < 4; i++) {
            uint64_t d = big->w[i] - small->w[i], under = big->w[i] < small->w[i];

            r.w[i] = d - borrow;
            borrow = under | (d < borrow);
        }
        if (sticky) {                           /* the lost bits belonged to the smaller */
            for (int i = 0; i < 4 && r.w[i]-- == 0; i++)
                ;
        }
    }
    len = wide_bits(&r);
    if (len == 0)
        return sticky ? (sr ? -0.0L : 0.0L) : x * y + z;
    drop = len - p;
    e = ep + drop;
    if (e < (long)emin - p) {                   /* subnormal result */
        drop += (long)emin - p - e;
        e = (long)emin - p;
    }
    if (drop > 0) {
        int half, rest = sticky;
        struct wide t = shr(r, drop - 1, &rest);

        half = (int)(t.w[0] & 1);
        q = drop >= 257 ? 0 : (t.w[0] >> 1) | (t.w[1] << 63);
        if (half && (rest || (q & 1))) {
            q++;
            if (q == 0 || (p < 64 && q >> p)) {
                q = 1ULL << (p - 1);
                e++;
            }
        }
    } else {
        q = r.w[0];
        e = ep;
    }
    if (q != 0 && e + 64 - __builtin_clzll(q) > emax)
        return sr ? -HUGE_VALL : HUGE_VALL;
    long double v = px_k_scalb((long double)q, e);
    return sr ? -v : v;
}
