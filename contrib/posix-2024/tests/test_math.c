/* <math.h>, <complex.h> and <fenv.h> compared with the libc, errors measured in ulps. */
#include "px_complex.h"
#include "px_fenv.h"
#include "px_math.h"
#include <errno.h>
#include <float.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static long checks, failures;

#define CHECK(cond) do { \
    checks++; \
    if (!(cond) && failures++ < 30) \
        printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
} while (0)

/* distance between got and want in units of the last place of a `bits`-bit format */
static double ulps(long double got, long double want, int bits, int emin)
{
    int e;

    if (isnan(got) && isnan(want))
        return 0;
    if (bits == 53 && isinf((double)want))
        want = (double)want;
    if (bits == 24 && isinf((float)want))
        want = (float)want;
    if (got == want)
        return signbit(got) == signbit(want) ? 0 : 1e9;
    if (!isfinite(got) || !isfinite(want))
        return 2e9;
    frexpl(want, &e);
    if (e < emin)
        e = emin;
    return (double)(fabsl(got - want) / ldexpl(1, e - bits));
}

struct stat { double worst; long double at, at2; };

static void note(struct stat *s, double u, long double x, long double y)
{
    if (u > s->worst) {
        s->worst = u;
        s->at = x;
        s->at2 = y;
    }
}

static void report(const char *name, const struct stat *s, double limit)
{
    checks++;
    if (s->worst > limit) {
        failures++;
        printf("FAIL %s: %.3g ulp at %La, %La\n", name, s->worst, s->at, s->at2);
    }
}

static double uniform(void) { return (rand() + rand() / (RAND_MAX + 1.0)) / (RAND_MAX + 1.0); }

/* a value in [lo, hi], often small in magnitude */
static double pick(double lo, double hi)
{
    double v = lo + uniform() * (hi - lo);

    if (rand() % 4 == 0)
        v = ldexp(v, -(rand() % 60));
    return v < lo ? lo : v;
}

static double any_double(void)
{
    uint64_t b = (uint64_t)rand() << 62 ^ (uint64_t)rand() << 31 ^ (uint64_t)rand();
    double d;

    memcpy(&d, &b, sizeof d);
    return isnan(d) ? NAN : d;     /* POSIX leaves signaling NaNs aside */
}

#define N 20000

/* double and float are checked against libc's long double results */
#define UNARY(fn, lo, hi, dlimit, llimit) do { \
    struct stat d = {0}, fl = {0}, ld = {0}; \
    for (int i = 0; i < N; i++) { \
        double x = pick(lo, hi); \
        float xf = (float)x; \
        long double xl = (long double)x + (long double)x * 0x1p-60L; \
        note(&d, ulps(px_##fn(x), fn##l((long double)x), 53, -1021), x, 0); \
        note(&fl, ulps(px_##fn##f(xf), fn##l((long double)xf), 24, -125), xf, 0); \
        note(&ld, ulps(px_##fn##l(xl), fn##l(xl), 64, -16381), xl, 0); \
    } \
    report(#fn, &d, dlimit); report(#fn "f", &fl, dlimit); report(#fn "l", &ld, llimit); \
} while (0)

#define BINARY(f, lox, hix, loy, hiy, dlimit, llimit) do { \
    struct stat d = {0}, ld = {0}; \
    for (int i = 0; i < N; i++) { \
        double x = pick(lox, hix), y = pick(loy, hiy); \
        note(&d, ulps(px_##f(x, y), f##l((long double)x, (long double)y), 53, -1021), x, y); \
        note(&ld, ulps(px_##f##l(x, y), f##l(x, y), 64, -16381), x, y); \
    } \
    report(#f, &d, dlimit); report(#f "l", &ld, llimit); \
} while (0)

/* results that must be identical, on arbitrary bit patterns */
#define SAME(a, b) do { \
    checks++; \
    long double a_ = (a), b_ = (b); \
    if (!((isnan(a_) && isnan(b_)) || (a_ == b_ && signbit(a_) == signbit(b_)))) \
        if (failures++ < 30) \
            printf("FAIL line %d: %La / %La for x=%a y=%a z=%a\n", __LINE__, a_, b_, x, y, z); \
} while (0)

static void test_exact(void)
{
    static const double edges[] = {0.0, -0.0, 1, -1, 0.5, -0.5, 1.5, -2.5, INFINITY, -INFINITY,
        NAN, DBL_MIN, -DBL_TRUE_MIN, DBL_MAX, -DBL_MAX, 0x1p52, 0x1p63, 3, 1e300};
    int ne = sizeof edges / sizeof *edges;

    for (int i = 0; i < 100000; i++) {
        double x = i < ne * ne ? edges[i / ne] : any_double();
        double y = i < ne * ne ? edges[i % ne] : any_double();
        double z = i % 3 ? any_double() : -x * y;
        float xf = (float)x, yf = (float)y, zf = (float)z;
        long double xl = x * (1 + 0x1p-60L), yl = y * (1 + 0x1p-62L), zl = z + (long double)x * 0x1p-70L;

        SAME(px_trunc(x), trunc(x)); SAME(px_floor(x), floor(x)); SAME(px_ceil(x), ceil(x));
        SAME(px_round(x), round(x)); SAME(px_rint(x), rint(x)); SAME(px_nearbyint(x), nearbyint(x));
        SAME(px_truncl(xl), truncl(xl)); SAME(px_ceill(xl), ceill(xl));
        SAME(px_fabs(x), fabs(x)); SAME(px_copysign(x, y), copysign(x, y));
        if (x != 0 || y != 0) {       /* which zero is returned is unspecified */
            SAME(px_fmax(x, y), fmax(x, y)); SAME(px_fmin(x, y), fmin(x, y));
        }
        SAME(px_fdim(x, y), fdim(x, y));
        SAME(px_fmod(x, y), fmod(x, y)); SAME(px_fmodl(xl, yl), fmodl(xl, yl));
        SAME(px_remainder(x, y), remainder(x, y)); SAME(px_remainderl(xl, yl), remainderl(xl, yl));
        int q1 = 0, q2 = 0;
        SAME(px_remquo(x, y, &q1), remquo(x, y, &q2));
        if (isfinite(x) && isfinite(y) && y != 0)
            CHECK(q1 % 8 == q2 % 8);
        SAME(px_sqrt(x), sqrt(x)); SAME(px_sqrtf(xf), sqrtf(xf)); SAME(px_sqrtl(xl), sqrtl(xl));
        SAME(px_fma(x, y, z), fma(x, y, z)); SAME(px_fmaf(xf, yf, zf), fmaf(xf, yf, zf));
        SAME(px_fmal(xl, yl, zl), fmal(xl, yl, zl));
        SAME(px_nextafter(x, y), nextafter(x, y)); SAME(px_nextafterf(xf, yf), nextafterf(xf, yf));
        SAME(px_nextafterl(xl, yl), nextafterl(xl, yl));
        SAME(px_nexttoward(x, yl), nexttoward(x, yl)); SAME(px_logb(x), logb(x));
        CHECK(px_ilogb(x) == ilogb(x));
        int e1, e2;
        double m1 = px_frexp(x, &e1), m2 = frexp(x, &e2);
        SAME(m1, m2);
        if (isfinite(x))
            CHECK(e1 == e2);
        double i1, i2;
        SAME(px_modf(x, &i1), modf(x, &i2));
        SAME(i1, i2);
        int k = rand() % 4200 - 2100;
        SAME(px_ldexp(x, k), ldexp(x, k)); SAME(px_scalbnf(xf, k), scalbnf(xf, k));
        if (fabs(x) < 1e18) {
            CHECK(px_lround(x) == lround(x) && px_llrint(x) == llrint(x));
        }
    }
}

static void test_functions(void)
{
    UNARY(exp, -740, 709, 1, 8);
    UNARY(exp2, -1070, 1023, 1, 8);
    UNARY(expm1, -40, 700, 2, 16);
    UNARY(log, 0, 1e6, 1, 4);
    UNARY(log2, 0, 1e6, 1, 4);
    UNARY(log10, 0, 1e6, 1, 4);
    UNARY(log1p, -0.999999, 1e6, 1, 4);
    UNARY(cbrt, -1e9, 1e9, 1, 4);
    UNARY(sin, -10, 10, 1, 4);
    UNARY(cos, -10, 10, 1, 4);
    UNARY(tan, -10, 10, 1, 8);
    UNARY(atan, -100, 100, 1, 4);
    UNARY(asin, -1, 1, 2, 8);
    UNARY(acos, -1, 1, 2, 8);
    UNARY(sinh, -700, 700, 2, 16);
    UNARY(cosh, -700, 700, 2, 16);
    UNARY(tanh, -20, 20, 2, 8);
    UNARY(asinh, -1e6, 1e6, 2, 8);
    UNARY(acosh, 1, 1e6, 2, 8);
    UNARY(atanh, -0.999999, 0.999999, 2, 8);
    UNARY(erf, -6, 6, 2, 16);
    UNARY(erfc, -6, 26, 2, 64);
    UNARY(tgamma, 0.01, 170, 2, 2000);
    BINARY(atan2, -100, 100, -100, 100, 1, 4);
    BINARY(hypot, -1e10, 1e10, -1e10, 1e10, 1, 4);
    BINARY(pow, 0, 100, -100, 100, 1, 16);
    BINARY(pow, 0.9, 1.1, -5000, 5000, 1, 16);

    /* argument reduction far from the origin */
    struct stat s = {0}, c = {0}, t = {0};
    for (int i = 0; i < 20000; i++) {
        double x = fabs(any_double());
        if (!isfinite(x))
            continue;
        note(&s, ulps(px_sin(x), sinl(x), 53, -1021), x, 0);
        note(&c, ulps(px_cos(x), cosl(x), 53, -1021), x, 0);
        note(&t, ulps(px_tan(x), tanl(x), 53, -1021), x, 0);
    }
    for (int k = 1; k < 2000; k++) {            /* near multiples of pi/2 */
        double x = k * 1.5707963267948966;
        note(&s, ulps(px_sin(x), sinl(x), 53, -1021), x, 0);
        note(&c, ulps(px_cos(x), cosl(x), 53, -1021), x, 0);
    }
    report("sin large", &s, 1);
    report("cos large", &c, 1);
    report("tan large", &t, 1);

    /* lgamma and Bessel functions lose relative accuracy near their zeros */
    struct stat lg = {0};
    for (int i = 0; i < N; i++) {
        double x = pick(3, 1000);
        note(&lg, ulps(px_lgamma(x), lgammal(x), 53, -1021), x, 0);
        x = pick(-20, 3);
        CHECK(fabs(px_lgamma(x) - (double)lgammal(x)) <= 1e-14 * (1 + fabs((double)lgammal(x))));
        CHECK(px_signgam == ((void)lgamma(x), signgam));
        x = pick(0.001, i % 2 ? 40 : 500);
        int n = rand() % 8;
        CHECK(fabs(px_j0(x) - j0(x)) < 2e-15 && fabs(px_j1(x) - j1(x)) < 2e-15);
        CHECK(fabs(px_jn(n, x) - jn(n, x)) < 2e-15);
        CHECK(fabs(px_y0(x) - y0(x)) < 4e-15 * (1 + fabs(y0(x))));
        CHECK(fabs(px_y1(x) - y1(x)) < 4e-15 * (1 + fabs(y1(x))));
        CHECK(fabs(px_yn(n, x) - yn(n, x)) < 1e-13 * (1 + fabs(yn(n, x))));
    }
    report("lgamma", &lg, 2);

    static const double special[] = {0.0, -0.0, 1, -1, 2, -2, 0.5, -0.5, 3, -3, INFINITY, -INFINITY, NAN};
    int ns = sizeof special / sizeof *special;
    for (int i = 0; i < ns; i++) {
        double x = special[i], y = 0, z = 0;
#define EDGE(f) CHECK(ulps(px_##f(x), f(x), 53, -1021) <= 1)
        EDGE(exp); EDGE(exp2); EDGE(expm1); EDGE(log); EDGE(log2); EDGE(log10); EDGE(log1p);
        EDGE(cbrt); EDGE(sin); EDGE(cos); EDGE(tan); EDGE(atan); EDGE(asin); EDGE(acos); EDGE(sinh);
        EDGE(cosh); EDGE(tanh); EDGE(asinh); EDGE(acosh); EDGE(atanh); EDGE(erf); EDGE(erfc);
        EDGE(tgamma); EDGE(lgamma); EDGE(j0);
        /* Bessel Y is accurate in absolute terms only, its zeros being close by */
        double b0 = px_y0(x), w0 = y0(x);
        CHECK((isnan(b0) && isnan(w0)) || b0 == w0 || fabs(b0 - w0) < 1e-15);
        for (int k = 0; k < ns; k++) {
            y = special[k];
            CHECK(ulps(px_pow(x, y), pow(x, y), 53, -1021) <= 1);
            CHECK(ulps(px_atan2(x, y), atan2(x, y), 53, -1021) <= 1);
            CHECK(ulps(px_hypot(x, y), hypot(x, y), 53, -1021) <= 1);
        }
    }
    errno = 0; px_log(-1); CHECK(errno == EDOM);
    errno = 0; px_exp(1000); CHECK(errno == ERANGE);
    errno = 0; px_sqrt(-1); CHECK(errno == EDOM);
}

/* complex results: error relative to the modulus */
static double cerr_of(long double _Complex got, long double _Complex want)
{
    long double scale = cabsl(want), d;

    if (!isfinite(creall(want)) || !isfinite(cimagl(want)))
        return 0;
    d = cabsl(got - want);
    return (double)(d / (scale > LDBL_MIN ? scale : LDBL_MIN));
}

#define COMPLEX(f) do { \
    double worst = 0; double _Complex at = 0; \
    for (int i = 0; i < N; i++) { \
        double _Complex z = CMPLX(pick(-5, 5), pick(-5, 5)); \
        double e = cerr_of(px_##f(z), f##l(z)); \
        if (e > worst) { worst = e; at = z; } \
    } \
    checks++; \
    if (worst > 1e-14) { \
        failures++; \
        printf("FAIL " #f ": %g at %g%+gi\n", worst, creal(at), cimag(at)); \
    } \
} while (0)

static void test_complex(void)
{
    COMPLEX(csqrt); COMPLEX(cexp); COMPLEX(clog); COMPLEX(csin); COMPLEX(ccos); COMPLEX(ctan);
    COMPLEX(csinh); COMPLEX(ccosh); COMPLEX(ctanh); COMPLEX(casin); COMPLEX(cacos); COMPLEX(catan);
    COMPLEX(casinh); COMPLEX(cacosh); COMPLEX(catanh); COMPLEX(conj); COMPLEX(cproj);
    for (int i = 0; i < 1000; i++) {
        double _Complex z = CMPLX(pick(-5, 5), pick(-5, 5)), w = CMPLX(pick(-3, 3), pick(-3, 3));
        CHECK(cerr_of(px_cpow(z, w), cpowl(z, w)) < 1e-13);
        CHECK(ulps(px_cabs(z), cabsl(z), 53, -1021) <= 1 && ulps(px_carg(z), cargl(z), 53, -1021) <= 1);
        CHECK(px_creal(z) == creal(z) && px_cimag(z) == cimag(z));
    }
    /* branch cuts follow the sign of zero */
    static const double parts[] = {-2, -0.5, -0.0, 0.0, 0.5, 2};
    for (int i = 0; i < 6; i++)
        for (int k = 0; k < 6; k++) {
            double _Complex z = CMPLX(parts[i], parts[k]);
#define CUT(f) do { double _Complex a = px_##f(z), b = f(z); \
    if (isfinite(creal(b)) && isfinite(cimag(b))) { \
        CHECK(cabs(a - b) < 1e-13 && signbit(creal(a)) == signbit(creal(b)) && signbit(cimag(a)) == signbit(cimag(b))); \
        if (!(cabs(a - b) < 1e-13 && signbit(creal(a)) == signbit(creal(b)) && signbit(cimag(a)) == signbit(cimag(b)))) \
            printf("  " #f "(%g,%g) = (%g,%g) / (%g,%g)\n", creal(z), cimag(z), creal(a), cimag(a), creal(b), cimag(b)); \
    } } while (0)
            CUT(csqrt); CUT(clog); CUT(casin); CUT(cacos); CUT(catan); CUT(casinh); CUT(cacosh); CUT(catanh);
        }
}

static void test_fenv(void)
{
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    volatile double one = 1, three = 3, zero = 0, sink;

    for (int i = 0; i < 4; i++) {
        CHECK(px_fesetround(modes[i]) == 0 && px_fegetround() == modes[i] && fegetround() == modes[i]);
        double mine = one / three;
        fesetround(modes[i]);
        CHECK(mine == one / three);
    }
    px_fesetround(FE_TONEAREST);
    CHECK(px_fesetround(1234) != 0);
    CHECK(px_feclearexcept(FE_ALL_EXCEPT) == 0 && fetestexcept(FE_ALL_EXCEPT) == 0);
    sink = one / zero;
    CHECK(px_fetestexcept(FE_ALL_EXCEPT) == FE_DIVBYZERO);
    fexcept_t saved;
    px_fegetexceptflag(&saved, FE_ALL_EXCEPT);
    CHECK(px_feraiseexcept(FE_OVERFLOW) == 0 && fetestexcept(FE_OVERFLOW));
    CHECK(px_fesetexceptflag(&saved, FE_ALL_EXCEPT) == 0 && !fetestexcept(FE_OVERFLOW) && fetestexcept(FE_DIVBYZERO));
    px_fenv_t env;
    CHECK(px_feholdexcept(&env) == 0 && !px_fetestexcept(FE_ALL_EXCEPT));
    sink = one / three;
    CHECK(px_feupdateenv(&env) == 0 && px_fetestexcept(FE_DIVBYZERO) && px_fetestexcept(FE_INEXACT));
    px_fesetround(FE_UPWARD);
    CHECK(px_fesetenv(PX_FE_DFL_ENV) == 0 && px_fegetround() == FE_TONEAREST && !px_fetestexcept(FE_ALL_EXCEPT));
    (void)sink;
}

int main(void)
{
    srand(24);
    test_exact();
    test_functions();
    test_complex();
    test_fenv();
    printf("%ld checks, %ld failures\n", checks, failures);
    return failures != 0;
}
