/* Long double kernels; float and double functions round their results.
 * Requires x86-64: 80-bit long double, SSE and x87 instructions. */
#ifndef PX_MATH_CORE_H
#define PX_MATH_CORE_H

#include <float.h>
#include <stdint.h>

_Static_assert(LDBL_MANT_DIG == 64, "needs the x87 extended format");

union px_ld {
    long double f;
    struct {
        uint64_t m;
        uint16_t se;            /* sign and biased exponent */
    } b;
};

#define PX_PI    3.14159265358979323846264338327950288L
#define PX_LN2   0.693147180559945309417232121458176568L
#define PX_LN10  2.30258509299404568401799145468436421L
#define PX_GAMMA 0.577215664901532860606512090082402431L

long double px_k_scalb(long double x, long n);
long double px_k_frexp(long double x, int *e);
long double px_k_trunc(long double x);
long double px_k_floor(long double x);
long double px_k_ceil(long double x);
long double px_k_round(long double x);
long double px_k_rint(long double x);
long double px_k_modf(long double x, long double *ipart);
long double px_k_fmod(long double x, long double y);
long double px_k_remquo(long double x, long double y, int *quo);
long double px_k_fma(long double x, long double y, long double z, int p, int emin, int emax);
long double px_k_sqrt(long double x);
long double px_k_cbrt(long double x);
long double px_k_hypot(long double x, long double y);

long double px_k_exp(long double x);
long double px_k_exp2(long double x);
long double px_k_expm1(long double x);
long double px_k_log(long double x);
long double px_k_log2(long double x);
long double px_k_log10(long double x);
long double px_k_log1p(long double x);
long double px_k_pow(long double x, long double y);

long double px_k_sin(long double x);
long double px_k_cos(long double x);
long double px_k_tan(long double x);
long double px_k_atan(long double x);
long double px_k_atan2(long double y, long double x);
long double px_k_asin(long double x);
long double px_k_acos(long double x);
long double px_k_sinh(long double x);
long double px_k_cosh(long double x);
long double px_k_tanh(long double x);
long double px_k_asinh(long double x);
long double px_k_acosh(long double x);
long double px_k_atanh(long double x);

long double px_k_erf(long double x);
long double px_k_erfc(long double x);
long double px_k_lgamma(long double x, int *sign);
long double px_k_tgamma(long double x);
long double px_k_jn(int n, long double x);
long double px_k_yn(int n, long double x);

int *px_signgam_location(void);

#endif
