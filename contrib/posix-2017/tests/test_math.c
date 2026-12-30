#define _DEFAULT_SOURCE
#include <complex.h>
#include <math.h>
#include <float.h>
#include <fenv.h>
#include <stdint.h>
#include "p17.h"
#undef fabs
P(fabs) P(floor) P(ceil) P(trunc) P(round) P(rint) P(sqrt) P(cbrt) P(exp) P(exp2) P(expm1) P(log) P(log10) P(log2) P(log1p)
P(sin) P(cos) P(tan) P(asin) P(acos) P(atan) P(sinh) P(cosh) P(tanh) P(asinh) P(acosh) P(atanh)
P(pow) P(atan2) P(fmod) P(remainder) P(hypot) P(copysign) P(fmax) P(fmin) P(fdim) P(frexp) P(ldexp) P(ilogb) P(lround) P(remquo)
P(erf) P(erfc) P(lgamma) P(tgamma) P(j0) P(j1) P(jn) P(y0) P(y1) P(yn) P(fma) P(fmaf) P(fmal) P(nextafter) P(nextafterf) P(nextafterl) P(nexttoward)
P(floorf) P(sinf) P(powf) P(cexp) P(clog) P(csqrt) P(csin) P(cacos) P(catanh)

static uint64_t rnd(void) { static uint64_t x = 2463534242ULL; x ^= x << 13; x ^= x >> 7; x ^= x << 17; return x; }
static double ulps(double a, double b) {
    if (a == b || (isnan(a) && isnan(b))) return 0;
    if (!isfinite(a) || !isfinite(b)) return 1e30;
    return fabs(a - b) / (nextafter(fabs(a), INFINITY) - fabs(a));
}
static double pick(double lo, double hi) { return lo + (hi - lo) * ((double)rnd() / 18446744073709551615.0); }
#define ONE(f, lo, hi, tol) do { double worst = 0, at = 0; for (int i = 0; i < 20000; i++) { double x = pick(lo, hi); \
    double u = ulps(f(x), p17_##f(x)); if (u > worst) worst = u, at = x; } CHECK(worst <= tol, #f " %.0f ulp at %.17g", worst, at); } while (0)
#define TWO(f, lo, hi, tol) do { double worst = 0; for (int i = 0; i < 20000; i++) { double x = pick(lo, hi), y = pick(lo, hi); \
    double u = ulps(f(x, y), p17_##f(x, y)); if (u > worst) worst = u; } CHECK(worst <= tol, #f " %.0f ulp", worst); } while (0)

int main(void) {
    ONE(floor, -1e6, 1e6, 0); ONE(ceil, -1e6, 1e6, 0); ONE(trunc, -1e6, 1e6, 0); ONE(round, -100, 100, 0); ONE(rint, -100, 100, 0);
    ONE(fabs, -10, 10, 0); ONE(sqrt, 0, 1e10, 0);
    ONE(cbrt, -1e6, 1e6, 4); ONE(exp, -700, 700, 2); ONE(exp2, -1000, 1000, 2); ONE(expm1, -30, 30, 2); ONE(log, 1e-9, 1e9, 1);
    ONE(log10, 1e-9, 1e9, 1); ONE(log2, 1e-9, 1e9, 1); ONE(log1p, -0.99, 100, 2); ONE(sin, -100, 100, 2); ONE(cos, -100, 100, 2);
    ONE(tan, -1.5, 1.5, 2); ONE(asin, -1, 1, 2); ONE(acos, -1, 1, 2); ONE(atan, -100, 100, 1); ONE(sinh, -50, 50, 3);
    ONE(cosh, -50, 50, 3); ONE(tanh, -20, 20, 3); ONE(asinh, -100, 100, 3); ONE(acosh, 1, 100, 3); ONE(atanh, -0.999, 0.999, 3);
    TWO(pow, 0.01, 30, 2); TWO(atan2, -10, 10, 1); TWO(fmod, -1000, 1000, 0); TWO(remainder, -1000, 1000, 0); TWO(hypot, -1e3, 1e3, 1);
    TWO(copysign, -1, 1, 0); TWO(fmax, -1, 1, 0); TWO(fmin, -1, 1, 0); TWO(fdim, -10, 10, 0);
    double sp[] = {0.0, -0.0, 1, -1, 0.5, -0.5, 2.5, INFINITY, -INFINITY, NAN, DBL_MAX, DBL_MIN, 4.9e-324};
    int n = sizeof sp / sizeof *sp;
#define S1(f) for (int i = 0; i < n; i++) { double a = f(sp[i]), b = p17_##f(sp[i]); \
    CHECK((ulps(a, b) <= 2 && (isnan(a) || signbit(a) == signbit(b))), #f "(%g) = %g, got %g", sp[i], a, b); }
    S1(floor) S1(ceil) S1(trunc) S1(round) S1(rint) S1(sqrt) S1(cbrt) S1(exp) S1(expm1) S1(log) S1(log1p) S1(atan) S1(sinh) S1(tanh) S1(asinh)
#define S2(f) for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) { double a = f(sp[i], sp[j]), b = p17_##f(sp[i], sp[j]); \
    CHECK(ulps(a, b) <= 2 && (isnan(a) || signbit(a) == signbit(b)), #f "(%g,%g) = %g, got %g", sp[i], sp[j], a, b); }
    S2(pow) S2(atan2) S2(fmod) S2(remainder) S2(hypot)
    for (int i = 0; i < 1000; i++) {
        double x = pick(-1e9, 1e9), y = pick(-1e3, 1e3); int e1, e2, q1, q2;
        CHECK(frexp(x, &e1) == p17_frexp(x, &e2) && e1 == e2, "frexp %g", x);
        CHECK(ilogb(x) == p17_ilogb(x) && lround(y) == p17_lround(y), "ilogb/lround %g", x);
        CHECK(ldexp(x, (int)y) == p17_ldexp(x, (int)y), "ldexp %g %d", x, (int)y);
        remquo(x, y, &q1); p17_remquo(x, y, &q2);
        CHECK((q1 % 8) == (q2 % 8), "remquo %g %g: %d %d", x, y, q1, q2);
        double complex z = CMPLX(pick(-5, 5), pick(-5, 5));
#define CZ(f) do { double complex a = f(z), b = p17_##f(z); CHECK(cabs(a - b) <= 1e-12 * (1 + cabs(a)), #f " %g%+gi: %g%+gi / %g%+gi", creal(z), cimag(z), creal(a), cimag(a), creal(b), cimag(b)); } while (0)
        CZ(cexp); CZ(clog); CZ(csqrt); CZ(csin); CZ(cacos); CZ(catanh);
    }
    ONE(erf, -6, 6, 2); ONE(erfc, -6, 26, 3); ONE(lgamma, 2.5, 1000, 3); ONE(lgamma, 0.001, 2.5, 8); ONE(tgamma, 0.001, 170, 8); ONE(tgamma, -20.9, -0.1, 16);
    S1(erf) S1(erfc) S1(lgamma) S1(tgamma) S2(nextafter)
    /* Bessel functions oscillate: compare absolutely */
#define BES(e, a, b) do { double u = e(a), v = p17_##e(b); CHECK(fabs(u - v) <= 4e-15 * (1 + fabs(u)), #e " %.17g %.17g at %.17g", u, v, x); } while (0)
    for (int i = 0; i < 20000; i++) {
        double x = pick(0.01, 100); int m = (int)pick(-8, 40);
        BES(j0, x, x); BES(j1, x, x); BES(y0, x, x); BES(y1, x, x);
        double u = jn(m, x), v = p17_jn(m, x); CHECK(fabs(u - v) <= 1e-13 * fabs(u) + 1e-14, "jn(%d,%.17g) %.17g %.17g", m, x, u, v);
        u = yn(m, x); v = p17_yn(m, x); CHECK(fabs(u - v) <= 1e-13 * fabs(u) + 1e-14, "yn(%d,%.17g) %.17g %.17g", m, x, u, v);
    }
    for (int i = 0; i < 300000; i++) {                /* fma: random bit patterns and near cancellations */
        union { uint64_t u; double d; } a = {rnd()}, b = {rnd()}, c = {rnd()};
        if (i % 3 == 1) a.d = pick(-1, 1), b.d = pick(-1, 1), c.d = -a.d * b.d;
        if (i % 3 == 2) a.d = pick(-1, 1) * 1e-160, b.d = pick(-1, 1) * 1e-160, c.d = pick(-1, 1) * 1e-320;
        double r = fma(a.d, b.d, c.d), t = p17_fma(a.d, b.d, c.d);
        CHECK(r == t || (isnan(r) && isnan(t)), "fma %a %a %a: %a %a", a.d, b.d, c.d, r, t);
        float fa = (float)pick(-4, 4), fb = (float)pick(-4, 4), fc = i & 1 ? -fa * fb : (float)pick(-4, 4);
        CHECK(fmaf(fa, fb, fc) == p17_fmaf(fa, fb, fc), "fmaf %a %a %a", fa, fb, fc);
        long double la = pick(-4, 4) + pick(-1, 1) * 1e-17L, lb = pick(-4, 4), lc = i & 1 ? -la * lb : pick(-4, 4);
        CHECK(fmal(la, lb, lc) == p17_fmal(la, lb, lc), "fmal %La %La %La", la, lb, lc);
        if (i < 20000) {
            CHECK(nextafterf(fa, fb) == p17_nextafterf(fa, fb), "nextafterf %a", fa);
            CHECK(nextafterl(la, lb) == p17_nextafterl(la, lb), "nextafterl %La", la);
            CHECK(nextafterl(0x1p10L, lb) == p17_nextafterl(0x1p10L, lb), "nextafterl power");
            CHECK(nexttoward(a.d, lc) == p17_nexttoward(a.d, lc) || isnan(a.d), "nexttoward %a", a.d);
        }
    }
    int modes[] = {FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    for (int m = 0; m < 3; m++) {
        fesetround(modes[m]);
        for (int i = 0; i < 20000; i++) {
            double a = pick(-1, 1), b = pick(-1, 1), c = i & 1 ? pick(-1, 1) : -a * b;
            CHECK(fma(a, b, c) == p17_fma(a, b, c), "fma mode %d: %a %a %a", m, a, b, c);
        }
    }
    fesetround(FE_TONEAREST);
    DONE();
}
