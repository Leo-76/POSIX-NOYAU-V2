/* <math.h> for x86-64. Elementary functions are evaluated in 80-bit extended precision with
 * x87 instructions, then rounded. Limits: sin/cos/tan lose accuracy for |x| > ~1e9 because the
 * x87 argument reduction uses a 66-bit pi; errno/exception reporting is partial. */
#include <errno.h>
#include <fenv.h>
#include <float.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>

typedef long double ld;
#define PI_L 3.14159265358979323846264338327950288L
#define LN2_L 0.693147180559945309417232121458176568L

static ld x_sqrt(ld x) { __asm__("fsqrt" : "+t"(x)); return x; }
static ld x_rint(ld x) { __asm__ volatile("frndint" : "+t"(x)); return x; }
static ld x_sin(ld x) { __asm__("fsin" : "+t"(x)); return x; }
static ld x_cos(ld x) { __asm__("fcos" : "+t"(x)); return x; }
static ld x_atan2(ld y, ld x) { ld r; __asm__("fpatan" : "=t"(r) : "0"(x), "u"(y) : "st(1)"); return r; }
static ld x_ylog2x(ld y, ld x) { ld r; __asm__("fyl2x" : "=t"(r) : "0"(x), "u"(y) : "st(1)"); return r; }
static ld x_ylog2xp1(ld y, ld x) { ld r; __asm__("fyl2xp1" : "=t"(r) : "0"(x), "u"(y) : "st(1)"); return r; }
static ld x_f2xm1(ld x) { __asm__("f2xm1" : "+t"(x)); return x; }
static ld x_scale(ld x, ld e) { ld r; __asm__("fscale" : "=t"(r) : "0"(x), "u"(e)); return r; }

/* 2^x */
static ld p2(ld x) {
    if (isnan(x)) return x;
    if (x > 16500) return (ld)INFINITY;
    if (x < -16500) return 0;
    ld n = x_rint(x);
    return x_scale(1 + x_f2xm1(x - n), n);
}

ld fabsl(ld x) { return __builtin_fabsl(x); }
ld copysignl(ld x, ld y) { return __builtin_copysignl(x, y); }
static ld roundmode(ld x, unsigned rc) {
    unsigned short old, cw;
    __asm__ volatile("fnstcw %0" : "=m"(old));
    cw = (unsigned short)((old & ~0x0c00) | rc);
    __asm__ volatile("fldcw %0" : : "m"(cw));
    ld r = x_rint(x);
    __asm__ volatile("fldcw %0" : : "m"(old));
    return r;
}
ld floorl(ld x) { return copysignl(roundmode(x, 0x400), x); }
ld ceill(ld x) { return copysignl(roundmode(x, 0x800), x); }
ld truncl(ld x) { return copysignl(roundmode(x, 0xc00), x); }
ld roundl(ld x) {
    ld t = truncl(x);
    if (fabsl(x - t) >= 0.5L) t += copysignl(1, x);
    return t;
}
ld rintl(ld x) {                       /* honours the SSE rounding direction */
    switch (fegetround()) {
    case FE_DOWNWARD: return copysignl(roundmode(x, 0x400), x);
    case FE_UPWARD: return copysignl(roundmode(x, 0x800), x);
    case FE_TOWARDZERO: return truncl(x);
    default: return copysignl(roundmode(x, 0), x);
    }
}
ld nearbyintl(ld x) {
    fexcept_t f;
    fegetexceptflag(&f, FE_INEXACT);
    ld r = rintl(x);
    fesetexceptflag(&f, FE_INEXACT);
    return r;
}
static long long tollong(ld x) {
    if (isnan(x) || x >= 9223372036854775808.0L || x < -9223372036854775808.0L) { feraiseexcept(FE_INVALID); return LLONG_MIN; }
    return (long long)x;
}
long lrintl(ld x) { return (long)tollong(rintl(x)); }
long long llrintl(ld x) { return tollong(rintl(x)); }
long lroundl(ld x) { return (long)tollong(roundl(x)); }
long long llroundl(ld x) { return tollong(roundl(x)); }

ld sqrtl(ld x) { if (x < 0) errno = EDOM; return x_sqrt(x); }
ld frexpl(ld x, int *e) {
    *e = 0;
    if (x == 0 || !isfinite(x)) return x;
    ld exp, m;
    __asm__("fxtract" : "=t"(m), "=u"(exp) : "0"(x));
    *e = (int)exp + 1;
    return m / 2;
}
ld scalblnl(ld x, long n) {
    if (n > 40000) n = 40000;
    if (n < -40000) n = -40000;
    return x == 0 || !isfinite(x) ? x : x_scale(x, (ld)n);
}
ld scalbnl(ld x, int n) { return scalblnl(x, n); }
ld ldexpl(ld x, int n) { return scalblnl(x, n); }
int ilogbl(ld x) {
    if (isnan(x)) { errno = EDOM; return FP_ILOGBNAN; }
    if (isinf(x)) { errno = EDOM; return INT_MAX; }
    if (x == 0) { errno = EDOM; return FP_ILOGB0; }
    int e; frexpl(x, &e);
    return e - 1;
}
ld logbl(ld x) {
    if (isnan(x)) return x;
    if (isinf(x)) return INFINITY;
    if (x == 0) { feraiseexcept(FE_DIVBYZERO); return -(ld)INFINITY; }
    return ilogbl(x);
}
ld modfl(ld x, ld *ip) {
    *ip = truncl(x);
    return copysignl(isinf(x) ? 0 : x - *ip, x);
}
static ld remain(ld x, ld y, int ieee, int *quo) {
    if (quo) *quo = 0;
    if (isnan(x) || isnan(y)) return x + y;
    if (isinf(x) || y == 0) { errno = EDOM; feraiseexcept(FE_INVALID); return NAN; }
    if (isinf(y)) return x;
    unsigned short sw;
    ld r = x;
    do {
        if (ieee) __asm__("fprem1; fnstsw %%ax" : "+t"(r), "=a"(sw) : "u"(y));
        else __asm__("fprem; fnstsw %%ax" : "+t"(r), "=a"(sw) : "u"(y));
    } while (sw & 0x400);
    if (quo) {
        int q = (sw >> 8 & 1) << 2 | (sw >> 14 & 1) << 1 | (sw >> 9 & 1);
        *quo = signbit(x) != signbit(y) ? -q : q;
    }
    if (r == 0) r = copysignl(0, x);
    return r;
}
ld fmodl(ld x, ld y) { return remain(x, y, 0, 0); }
ld remainderl(ld x, ld y) { return remain(x, y, 1, 0); }
ld remquol(ld x, ld y, int *q) { return remain(x, y, 1, q); }

ld fmaxl(ld a, ld b) { if (isnan(a)) return b; if (isnan(b)) return a; return a < b || (a == b && signbit(a)) ? b : a; }
ld fminl(ld a, ld b) { if (isnan(a)) return b; if (isnan(b)) return a; return a > b || (a == b && signbit(b)) ? b : a; }
ld fdiml(ld a, ld b) {
    if (isnan(a) || isnan(b)) return a - b;
    if (a <= b) return 0;
    ld r = a - b;
    if (isinf(r) && isfinite(a) && isfinite(b)) errno = ERANGE;
    return r;
}
ld nanl(const char *tag) { (void)tag; return __builtin_nanl(""); }

ld expl(ld x) {
    static const ld l2e = 1.44269504088896340735992468100189214L;
    return p2(x * l2e);
}
ld exp2l(ld x) { return p2(x); }
ld expm1l(ld x) {
    static const ld l2e = 1.44269504088896340735992468100189214L;
    ld y = x * l2e;
    if (x == 0) return x;
    return fabsl(y) < 1 ? x_f2xm1(y) : p2(y) - 1;
}
static ld logchk(ld x) {
    if (x < 0) { errno = EDOM; feraiseexcept(FE_INVALID); return NAN; }
    if (x == 0) { errno = ERANGE; feraiseexcept(FE_DIVBYZERO); return -(ld)INFINITY; }
    return 1;
}
#define LOG(NAME, CONSTOP) ld NAME(ld x) { if (isnan(x)) return x; ld c = logchk(x); if (c != 1) return c; \
    ld k; __asm__(CONSTOP : "=t"(k)); return x_ylog2x(k, x); }
LOG(logl, "fldln2")
LOG(log10l, "fldlg2")
LOG(log2l, "fld1")
ld log1pl(ld x) {
    if (isnan(x) || x == 0) return x;
    ld c = logchk(1 + x);
    if (c != 1) return c;
    if (fabsl(x) < 0.29L) { ld k; __asm__("fldln2" : "=t"(k)); return x_ylog2xp1(k, x); }
    return logl(1 + x);
}
ld powl(ld x, ld y) {
    if (y == 0 || x == 1) return 1;
    if (isnan(x) || isnan(y)) return x + y;
    if (isinf(y)) {
        ld a = fabsl(x);
        if (a == 1) return 1;
        return (a > 1) == (y > 0) ? (ld)INFINITY : 0;
    }
    int yint = truncl(y) == y, odd = yint && fmodl(y, 2) != 0;
    ld sign = signbit(x) && odd ? -1 : 1;
    if (x == 0) {
        if (y < 0) { errno = ERANGE; feraiseexcept(FE_DIVBYZERO); return sign * (ld)INFINITY; }
        return sign * 0.0L;
    }
    if (isinf(x)) return sign * (y > 0 ? (ld)INFINITY : 0);
    if (x < 0 && !yint) { errno = EDOM; feraiseexcept(FE_INVALID); return NAN; }
    ld a = fabsl(x);
    /* small integer exponents: repeated squaring keeps exact results exact */
    if (yint && fabsl(y) <= 64) {
        ld r = 1, b = a;
        for (int n = (int)fabsl(y); n; n >>= 1, b *= b) if (n & 1) r *= b;
        return sign * (y < 0 ? 1 / r : r);
    }
    return sign * p2(x_ylog2x(y, a));
}
/* Cody-Waite reduction by pi/2 split in 33-bit pieces, exact for |x| < 2^30. */
static ld reduce(ld x, long long *quad) {
    ld k = x_rint(x * 0.636619772367581343075535053490057448L);
    *quad = (long long)k;
    ld r = x - k * 1.57079632673412561417e+00L;
    r -= k * 6.07710050630396597660e-11L;
    r -= k * 2.02226624871116645580e-21L;
    r -= k * 8.47842766036889956997e-32L;
    return r;
}
static ld trig(ld x, int shift) {           /* sin(x + shift*pi/2) */
    if (isinf(x)) { errno = EDOM; feraiseexcept(FE_INVALID); return NAN; }
    if (!(fabsl(x) < 0x1p30L)) return shift ? x_cos(fmodl(x, 2 * PI_L)) : x_sin(fmodl(x, 2 * PI_L));
    long long q = 0;
    ld r = fabsl(x) < 0.78L ? x : reduce(x, &q);
    q += shift;
    ld v = q & 1 ? x_cos(r) : x_sin(r);
    return q & 2 ? -v : v;
}
ld sinl(ld x) { return x == 0 ? x : trig(x, 0); }
ld cosl(ld x) { return trig(x, 1); }
ld tanl(ld x) { return x == 0 ? x : trig(x, 0) / trig(x, 1); }
ld atan2l(ld y, ld x) { return x_atan2(y, x); }
ld atanl(ld x) { return x_atan2(x, 1); }
ld asinl(ld x) { if (fabsl(x) > 1) { errno = EDOM; return NAN; } return x_atan2(x, x_sqrt((1 - x) * (1 + x))); }
ld acosl(ld x) { if (fabsl(x) > 1) { errno = EDOM; return NAN; } return x_atan2(x_sqrt((1 - x) * (1 + x)), x); }
ld sinhl(ld x) {
    ld a = fabsl(x), r;
    if (a < 22) { ld t = expm1l(a); r = (t + t / (t + 1)) / 2; }
    else r = p2(a * 1.44269504088896340735992468100189214L - 1);
    return copysignl(r, x);
}
ld coshl(ld x) {
    ld a = fabsl(x);
    if (a < 22) { ld e = expl(a); return (e + 1 / e) / 2; }
    return p2(a * 1.44269504088896340735992468100189214L - 1);
}
ld tanhl(ld x) {
    ld a = fabsl(x), r = 1;
    if (isnan(x)) return x;
    if (a < 25) { ld t = expm1l(2 * a); r = t / (t + 2); }
    return copysignl(r, x);
}
ld asinhl(ld x) {
    ld a = fabsl(x);
    ld r = a > 0x1p32L ? logl(a) + LN2_L : log1pl(a + a * a / (1 + x_sqrt(1 + a * a)));
    return copysignl(r, x);
}
ld acoshl(ld x) {
    if (x < 1) { errno = EDOM; return NAN; }
    if (x > 0x1p32L) return logl(x) + LN2_L;
    ld t = x - 1;
    return log1pl(t + x_sqrt(2 * t + t * t));
}
ld atanhl(ld x) {
    ld a = fabsl(x);
    if (a > 1) { errno = EDOM; return NAN; }
    if (a == 1) { errno = ERANGE; return copysignl(INFINITY, x); }
    return copysignl(log1pl(2 * a / (1 - a)) / 2, x);
}
ld cbrtl(ld x) {
    if (x == 0 || !isfinite(x)) return x;
    ld a = fabsl(x), r = p2(x_ylog2x(1.0L / 3, a));
    r -= (r - a / (r * r)) / 3;
    return copysignl(r, x);
}
ld hypotl(ld x, ld y) {
    x = fabsl(x); y = fabsl(y);
    if (isinf(x) || isinf(y)) return INFINITY;
    if (isnan(x) || isnan(y)) return x + y;
    if (x < y) { ld t = x; x = y; y = t; }
    if (x == 0) return 0;
    ld r = y / x;
    return x * x_sqrt(1 + r * r);
}
