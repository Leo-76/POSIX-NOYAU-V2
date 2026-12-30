/* <math.h>: erf/gamma/Bessel families, fma and nextafter. */
#include <errno.h>
#include <fenv.h>
#include <float.h>
#include <math.h>
#include <stdint.h>
#include <string.h>
typedef long double ld;
#define PI_L 3.14159265358979323846264338327950288L
#define EULER_L 0.57721566490153286060651209008240243L

/* ---- error function ---- */
static ld erf_series(ld x) {
    ld term = x, sum = x, x2 = x * x;
    for (int n = 1; n < 200; n++) {
        term *= -x2 / n;
        ld t = term / (2 * n + 1);
        sum += t;
        if (fabsl(t) < fabsl(sum) * LDBL_EPSILON / 4) break;
    }
    return sum * 1.12837916709551257389615890312154517L;
}
static ld erfc_tail(ld x) {                    /* x >= 2: continued fraction */
    if (x > 110) return 0;                     /* far below the smallest double */
    ld f = x;
    for (int n = x < 3 ? 120 : x < 6 ? 60 : 30; n >= 1; n--) f = x + (n / 2.0L) / f;
    ld hi = (float)x;                          /* exp(-x*x) without losing the low bits of x*x */
    return expl(-hi * hi) * expl(-(x - hi) * (x + hi)) / (f * 1.77245385090551602729816748334114518L);
}
long double erfl(long double x) {
    if (isnan(x)) return x + x;
    if (fabsl(x) < 2) return x == 0 ? x : erf_series(x);
    ld r = fabsl(x) > 8 ? 1.0L - LDBL_EPSILON / 8 : 1 - erfc_tail(fabsl(x));
    if (isinf(x)) r = 1;
    return copysignl(r, x);
}
long double erfcl(long double x) {
    if (isnan(x)) return x + x;
    if (isinf(x)) return x > 0 ? 0 : 2;
    if (x >= 2) { ld r = erfc_tail(x); if (r == 0) errno = ERANGE; return r; }
    if (x <= -2) return 2 - erfc_tail(-x);
    return 1 - erf_series(x);
}
double erf(double x) { return (double)erfl(x); }
float erff(float x) { return (float)erfl(x); }
double erfc(double x) { double r = (double)erfcl(x); if (r == 0 && isfinite(x)) errno = ERANGE; return r; }
float erfcf(float x) { float r = (float)erfcl(x); if (r == 0 && isfinite(x)) errno = ERANGE; return r; }

/* ---- gamma ---- */
static ld zeta_minus_one(int k) {              /* zeta(k) - 1 by Euler-Maclaurin */
    static ld cache[96];
    const int N = 40;
    if (k < 96 && cache[k] != 0) return cache[k];
    ld s = 0;
    for (int n = 2; n < N; n++) s += powl(n, -k);
    ld p = powl(N, -k);
    s += p * N / (k - 1) + p / 2;
    s += k * p / (12.0L * N);
    s -= (ld)k * (k + 1) * (k + 2) * p / (720.0L * N * N * N);
    s += (ld)k * (k + 1) * (k + 2) * (k + 3) * (k + 4) * p / (30240.0L * powl(N, 5));
    s -= (ld)k * (k + 1) * (k + 2) * (k + 3) * (k + 4) * (k + 5) * (k + 6) * p / (1209600.0L * powl(N, 7));
    if (k < 96) cache[k] = s;
    return s;
}
/* log gamma(1+e) and log gamma(2+e) near their zeros */
static ld lg_near(ld e, int two) {
    ld sum = two ? (1 - EULER_L) * e : -EULER_L * e, p = e;
    for (int k = 2; k < 90; k++) {
        p *= -e;                               /* p = (-1)^(k+1) e^k */
        ld z = zeta_minus_one(k) + (two ? 0 : 1);
        ld t = -p * z / k;
        sum += t;
        if (fabsl(t) <= fabsl(sum) * LDBL_EPSILON / 4) break;
    }
    return sum;
}
static ld stirling(ld x) {                     /* log gamma for x >= 12 */
    static const ld b[] = {1.0L / 12, -1.0L / 360, 1.0L / 1260, -1.0L / 1680, 1.0L / 1188, -691.0L / 360360,
                           1.0L / 156, -3617.0L / 122400, 43867.0L / 244188, -174611.0L / 125400};
    ld s = 0, p = 1 / x, x2 = 1 / (x * x);
    for (int i = 0; i < 10; i++, p *= x2) s += b[i] * p;
    return (x - 0.5L) * logl(x) - x + 0.91893853320467274178032973640561764L + s;
}
static ld sinpi_l(ld x) {                      /* sin(pi x) with an exact argument reduction */
    ld r = x - 2 * floorl(x / 2);              /* [0, 2) */
    int neg = 0;
    if (r >= 1) r -= 1, neg = 1;
    if (r > 0.5L) r = 1 - r;
    ld s = sinl(PI_L * r);
    return neg ? -s : s;
}
static ld lgamma_sign(ld x, int *sign) {
    *sign = 1;
    if (isnan(x)) return x + x;
    if (isinf(x)) return INFINITY;
    if (x <= 0 && x == floorl(x)) { if (x == 0 && signbit(x)) *sign = -1; errno = ERANGE; return 1 / 0.0L; }
    if (x < 0) {
        ld s = sinpi_l(x);
        int inner;
        if (s < 0) *sign = -1;
        return logl(PI_L / fabsl(s)) - lgamma_sign(1 - x, &inner);
    }
    if (fabsl(x - 1) < 0.25L) return lg_near(x - 1, 0);
    if (fabsl(x - 2) < 0.25L) return lg_near(x - 2, 1);
    if (x < 0x1p-70L) return -logl(x);
    if (x >= 12) return stirling(x);
    ld prod = 1;
    while (x < 12) prod *= x, x += 1;
    return stirling(x) - logl(prod);
}
long double lgammal(long double x) { int s; ld r = lgamma_sign(x, &s); signgam = s; return r; }
double lgamma(double x) { return (double)lgammal(x); }
float lgammaf(float x) { return (float)lgammal(x); }
long double tgammal(long double x) {
    if (isnan(x)) return x + x;
    if (x == 0) { errno = ERANGE; return 1 / x; }
    if (x < 0 && (x == floorl(x) || isinf(x))) { errno = EDOM; return (x - x) / (x - x); }
    if (x == floorl(x) && x <= 25) { ld r = 1; for (int i = 2; i < x; i++) r *= i; return r; }
    if (isinf(x)) return x;
    if (x > 1756) { errno = ERANGE; return LDBL_MAX * 2; }
    int sign;
    if (x < -1760) { errno = ERANGE; return (fmodl(floorl(x), 2) == 0 ? 0.0L : -0.0L); }
    ld r;
    if (x > 0 && x < 12) {                     /* shift down from the Stirling range: no log/exp error */
        ld prod = 1, y = x;
        while (y < 12) prod *= y, y += 1;
        r = expl(stirling(y)) / prod;
        sign = 1;
    } else r = expl(lgamma_sign(x, &sign));
    return sign * r;
}
double tgamma(double x) { double r = (double)tgammal(x); if ((isinf(r) || r == 0) && isfinite(x)) errno = errno == EDOM ? EDOM : ERANGE; return r; }
float tgammaf(float x) { float r = (float)tgammal(x); if ((isinf(r) || r == 0) && isfinite(x)) errno = errno == EDOM ? EDOM : ERANGE; return r; }

/* ---- Bessel functions ---- */
#define BESSEL_SWITCH 30.0L
#define NJ 160
/* J_0..J_{NJ-1} by Miller's backward recurrence, for |x| <= BESSEL_SWITCH */
static void miller(ld x, ld *j) {
    memset(j, 0, NJ * sizeof *j);
    if (x == 0) { j[0] = 1; return; }
    ld next = 0, cur = 1e-300L, sum = 0;
    for (int k = NJ; k > 0; k--) {
        ld prev = 2 * k / x * cur - next;
        next = cur; cur = prev;
        j[k - 1] = cur;
        if (fabsl(cur) > 1e1000L) { for (int i = k - 1; i < NJ; i++) j[i] *= 1e-1000L; cur *= 1e-1000L; next *= 1e-1000L; sum *= 1e-1000L; }
        if ((k - 1) % 2 == 0 && k > 1) sum += 2 * cur;
    }
    sum += cur;
    for (int i = 0; i < NJ; i++) j[i] /= sum;
}
/* Hankel asymptotic expansion, x > BESSEL_SWITCH, order 0 or 1 */
static void hankel(int n, ld x, ld *jn, ld *yn) {
    ld mu = 4.0L * n * n, p = 1, q = 0, t = 1;
    for (int k = 1; k < 60; k++) {
        ld next = t * (mu - (2.0L * k - 1) * (2.0L * k - 1)) / (k * 8 * x);
        if (fabsl(next) > fabsl(t) && k > 2) break;
        t = next;
        if (k % 2) q += (k % 4 == 1 ? t : -t); else p += (k % 4 == 0 ? t : -t);
        if (fabsl(t) < LDBL_EPSILON / 4) break;
    }
    ld s = sinl(x), c = cosl(x), cc, ss, r = 0.707106781186547524400844362104849039L;
    if (n == 0) cc = (c + s) * r, ss = (s - c) * r;          /* x - pi/4 */
    else cc = (s - c) * r, ss = -(s + c) * r;                /* x - 3pi/4 */
    ld a = sqrtl(2 / (PI_L * x));
    *jn = a * (p * cc - q * ss);
    *yn = a * (p * ss + q * cc);
}
static ld bessel_j(int n, ld x) {
    int sign = 1;
    if (n < 0) { n = -n; if (n & 1) sign = -sign; }
    if (x < 0) { x = -x; if (n & 1) sign = -sign; }
    if (isinf(x)) return sign * 0.0L;
    if (x == 0) return n ? sign * 0.0L : 1;
    if (x <= BESSEL_SWITCH && n < NJ - 60) { ld j[NJ]; miller(x, j); return sign * j[n]; }
    if (x > BESSEL_SWITCH && n < x) {
        ld a, b, y;
        hankel(0, x, &a, &y); if (!n) return sign * a;
        hankel(1, x, &b, &y);
        for (int k = 1; k < n; k++) { ld c = 2 * k / x * b - a; a = b; b = c; }
        return sign * b;
    }
    /* order above the argument: backward recurrence from far above, normalised with J0 or J1 */
    int top = n + 60 + (int)sqrtl(100.0L * n);
    ld next = 0, cur = 1e-300L, at_n = 0, j1v = 0;
    for (int k = top; k > 0; k--) {
        ld prev = 2 * k / x * cur - next;
        next = cur; cur = prev;
        if (k - 1 == n) at_n = cur;
        if (k - 1 == 1) j1v = cur;
        if (fabsl(cur) > 1e1000L) { cur *= 1e-1000L; next *= 1e-1000L; at_n *= 1e-1000L; j1v *= 1e-1000L; }
    }
    ld ref0 = bessel_j(0, x), ref1 = bessel_j(1, x);
    return sign * at_n * (fabsl(ref0) > fabsl(ref1) ? ref0 / cur : ref1 / j1v);
}
static void y01(ld x, ld *y0, ld *y1) {
    if (x > BESSEL_SWITCH) { ld j; hankel(0, x, &j, y0); hankel(1, x, &j, y1); return; }
    ld j[NJ];
    miller(x, j);
    ld lg = logl(x / 2) + EULER_L, s0 = 0, s1 = 0;
    for (int k = 1; 2 * k + 1 < NJ; k++) {
        ld sg = k & 1 ? 1 : -1;
        s0 += sg * j[2 * k] / k;
        s1 += sg * (j[2 * k - 1] - j[2 * k + 1]) / k;
    }
    *y0 = 2 / PI_L * (lg * j[0] + 2 * s0);
    *y1 = 2 / PI_L * (lg * j[1] - j[0] / x - s1);
}
static ld bessel_y(int n, ld x) {
    if (isnan(x)) return x + x;
    if (x < 0) { errno = EDOM; return -HUGE_VALL * 0; }
    if (x == 0) { errno = ERANGE; return n < 0 && (n & 1) ? HUGE_VALL : -HUGE_VALL; }
    if (isinf(x)) return 0;
    int sign = 1;
    if (n < 0) { n = -n; if (n & 1) sign = -1; }
    ld a, b;
    y01(x, &a, &b);
    if (!n) return a;
    for (int k = 1; k < n && !isinf(b); k++) { ld c = 2 * k / x * b - a; a = b; b = c; }
    return sign * b;
}
double j0(double x) { return isnan(x) ? x + x : (double)bessel_j(0, x); }
double j1(double x) { return isnan(x) ? x + x : (double)bessel_j(1, x); }
double jn(int n, double x) { return isnan(x) ? x + x : (double)bessel_j(n, x); }
double y0(double x) { return (double)bessel_y(0, x); }
double y1(double x) { return (double)bessel_y(1, x); }
double yn(int n, double x) { return (double)bessel_y(n, x); }

/* ---- fused multiply-add, computed exactly and rounded once ---- */
typedef struct { uint64_t w[4]; } Wide;                  /* 256-bit magnitude, w[0] lowest */
static int top_bit(const Wide *a) { for (int i = 3; i >= 0; i--) if (a->w[i]) return i * 64 + 63 - __builtin_clzll(a->w[i]); return -1; }
static void shift_left(Wide *a, int s) {
    for (int i = 3; i >= 0; i--) {
        int k = i - s / 64;
        uint64_t v = k >= 0 ? a->w[k] << (s % 64) : 0;
        if (s % 64 && k >= 1) v |= a->w[k - 1] >> (64 - s % 64);
        a->w[i] = v;
    }
}
static int shift_right(Wide *a, int s) {                 /* returns whether nonzero bits fell off */
    int sticky = 0;
    if (s >= 256) { sticky = top_bit(a) >= 0; memset(a, 0, sizeof *a); return sticky; }
    for (int i = 0; i < s / 64; i++) sticky |= a->w[i] != 0;
    if (s % 64) sticky |= (a->w[s / 64] << (64 - s % 64)) != 0;
    for (int i = 0; i < 4; i++) {
        int k = i + s / 64;
        uint64_t v = k < 4 ? a->w[k] >> (s % 64) : 0;
        if (s % 64 && k + 1 < 4) v |= a->w[k + 1] << (64 - s % 64);
        a->w[i] = v;
    }
    return sticky;
}
static int wide_cmp(const Wide *a, const Wide *b) { for (int i = 3; i >= 0; i--) if (a->w[i] != b->w[i]) return a->w[i] > b->w[i] ? 1 : -1; return 0; }
static void wide_add(Wide *a, const Wide *b) { unsigned __int128 c = 0; for (int i = 0; i < 4; i++) { c += (unsigned __int128)a->w[i] + b->w[i]; a->w[i] = (uint64_t)c; c >>= 64; } }
static void wide_sub(Wide *a, const Wide *b) { uint64_t borrow = 0; for (int i = 0; i < 4; i++) { uint64_t x = a->w[i], y = b->w[i]; a->w[i] = x - y - borrow; borrow = x < y || (x == y && borrow); } }
/* split a finite non-zero value into an integer mantissa and exponent */
static uint64_t split(ld x, int *e, int *neg) {
    *neg = signbit(x) != 0;
    ld m = frexpl(fabsl(x), e);
    *e -= 64;
    return (uint64_t)ldexpl(m, 64);
}
static ld soft_fma(ld x, ld y, ld z, int bits, int min_ulp, ld max) {
    int ex, ey, ez, nx, ny, nz;
    uint64_t mx = split(x, &ex, &nx), my = split(y, &ey, &ny), mz = split(z, &ez, &nz);
    unsigned __int128 p = (unsigned __int128)mx * my;
    Wide a = {{(uint64_t)p, (uint64_t)(p >> 64), 0, 0}}, b = {{mz, 0, 0, 0}};
    int ea = ex + ey, eb = ez, na = nx ^ ny, nb = nz;
    int sa = 253 - top_bit(&a), sb = 253 - top_bit(&b);
    shift_left(&a, sa); ea -= sa; shift_left(&b, sb); eb -= sb;
    if (ea < eb || (ea == eb && wide_cmp(&a, &b) < 0)) { Wide t = a; a = b; b = t; int i = ea; ea = eb; eb = i; i = na; na = nb; nb = i; }
    int sticky = shift_right(&b, ea - eb > 1000 ? 1000 : ea - eb);
    if (na == nb) wide_add(&a, &b);
    else {
        wide_sub(&a, &b);
        if (sticky) { Wide one = {{1, 0, 0, 0}}; wide_sub(&a, &one); }
    }
    int mode = fegetround();
    int msb = top_bit(&a);
    if (msb < 0) return mode == FE_DOWNWARD ? -0.0L : 0.0L;
    int q = msb + ea - (bits - 1);
    if (q < min_ulp) q = min_ulp;
    int shift = q - ea, half = 0, rest = sticky;
    if (shift > 0) {
        Wide t = a;
        rest |= shift_right(&t, shift - 1);
        half = (int)(t.w[0] & 1);
        shift_right(&a, shift);
    } else shift_left(&a, -shift);
    uint64_t keep = a.w[0];
    int up = mode == FE_TONEAREST ? half && (rest || (keep & 1)) : mode == FE_UPWARD ? !na && (half || rest) : mode == FE_DOWNWARD ? na && (half || rest) : 0;
    ld r;
    if (up && keep == (bits == 64 ? UINT64_MAX : (1ULL << bits) - 1)) r = ldexpl(1, q + bits);
    else r = ldexpl((ld)(keep + (unsigned)up), q);
    if (r > max) {
        errno = ERANGE;
        feraiseexcept(FE_OVERFLOW | FE_INEXACT);
        if (mode == FE_TOWARDZERO || (mode == FE_UPWARD && na) || (mode == FE_DOWNWARD && !na)) r = max;
        else r = __builtin_infl();
    } else if (half || rest) feraiseexcept(FE_INEXACT);
    return na ? -r : r;
}
static int fma_special(ld x, ld y, ld z) { return !isfinite(x) || !isfinite(y) || !isfinite(z) || x == 0 || y == 0 || z == 0; }
/* if x*y is zero the sum is exact; if z is zero the product is rounded once by the hardware */
long double fmal(long double x, long double y, long double z) {
    if (fma_special(x, y, z)) {
        if (isfinite(x) && isfinite(y) && !isfinite(z)) return z + z;
        if (z == 0 && x != 0 && y != 0) return x * y;
        return x * y + z;
    }
    return soft_fma(x, y, z, 64, -16445, LDBL_MAX);
}
double fma(double x, double y, double z) {
    if (fma_special(x, y, z)) {
        if (isfinite(x) && isfinite(y) && !isfinite(z)) return z + z;
        if (z == 0 && x != 0 && y != 0) return x * y;
        return x * y + z;
    }
    return (double)soft_fma(x, y, z, 53, -1074, DBL_MAX);
}
float fmaf(float x, float y, float z) {
    if (fma_special(x, y, z)) {
        if (isfinite(x) && isfinite(y) && !isfinite(z)) return z + z;
        if (z == 0 && x != 0 && y != 0) return x * y;
        return x * y + z;
    }
    return (float)soft_fma(x, y, z, 24, -149, FLT_MAX);
}

/* ---- neighbouring values ---- */
#define NEXT(NAME, T, U, TO) \
T NAME(T x, TO y) { \
    if (isnan(x) || isnan(y)) return (T)(x + y); \
    if ((TO)x == y) return (T)y; \
    U u; memcpy(&u, &x, sizeof u); \
    if (x == 0) { u = 1; T r; memcpy(&r, &u, sizeof r); feraiseexcept(FE_UNDERFLOW | FE_INEXACT); errno = ERANGE; return y < 0 ? -r : r; } \
    if (((TO)x < y) == (x > 0)) u++; else u--; \
    T r; memcpy(&r, &u, sizeof r); \
    if (isinf(r) && isfinite(x)) { errno = ERANGE; feraiseexcept(FE_OVERFLOW | FE_INEXACT); } \
    else if (!isnormal(r)) { errno = ERANGE; feraiseexcept(FE_UNDERFLOW | FE_INEXACT); } \
    return r; \
}
NEXT(nextafter, double, uint64_t, double)
NEXT(nextafterf, float, uint32_t, float)
NEXT(nexttoward, double, uint64_t, long double)
NEXT(nexttowardf, float, uint32_t, long double)
long double nextafterl(long double x, long double y) {
    if (isnan(x) || isnan(y)) return x + y;
    if (x == y) return y;
    if (x == 0) { errno = ERANGE; return y < 0 ? -LDBL_TRUE_MIN : LDBL_TRUE_MIN; }
    uint64_t m; uint16_t se;                          /* x87 format: explicit integer bit */
    memcpy(&m, &x, 8); memcpy(&se, (char *)&x + 8, 2);
    int e = se & 0x7fff;
    if ((x < y) == (x > 0)) {                         /* away from zero */
        m++;
        if (!m) m = 1ULL << 63, e++;
        else if (!e && m >> 63) e = 1;
    } else {
        if (e && m == 1ULL << 63) { e--; m = e ? UINT64_MAX : (1ULL << 63) - 1; }
        else m--;
    }
    se = (uint16_t)((se & 0x8000) | e);
    ld r = 0;
    memcpy(&r, &m, 8); memcpy((char *)&r + 8, &se, 2);
    if (isinf(r) || !isnormal(r)) errno = ERANGE;
    return r;
}
long double nexttowardl(long double x, long double y) { return nextafterl(x, y); }
