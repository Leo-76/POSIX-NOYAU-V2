/* <math.h>; every function is prefixed with px_. */
#ifndef PX_MATH_H
#define PX_MATH_H

#include <math.h>

extern int px_signgam;

double px_acos(double x);
float px_acosf(float x);
double px_acosh(double x);
float px_acoshf(float x);
long double px_acoshl(long double x);
long double px_acosl(long double x);
double px_asin(double x);
float px_asinf(float x);
double px_asinh(double x);
float px_asinhf(float x);
long double px_asinhl(long double x);
long double px_asinl(long double x);
double px_atan(double x);
double px_atan2(double y, double x);
float px_atan2f(float y, float x);
long double px_atan2l(long double y, long double x);
float px_atanf(float x);
double px_atanh(double x);
float px_atanhf(float x);
long double px_atanhl(long double x);
long double px_atanl(long double x);
double px_cbrt(double x);
float px_cbrtf(float x);
long double px_cbrtl(long double x);
double px_ceil(double x);
float px_ceilf(float x);
long double px_ceill(long double x);
double px_copysign(double x, double y);
float px_copysignf(float x, float y);
long double px_copysignl(long double x, long double y);
double px_cos(double x);
float px_cosf(float x);
double px_cosh(double x);
float px_coshf(float x);
long double px_coshl(long double x);
long double px_cosl(long double x);
double px_erf(double x);
double px_erfc(double x);
float px_erfcf(float x);
long double px_erfcl(long double x);
float px_erff(float x);
long double px_erfl(long double x);
double px_exp(double x);
double px_exp2(double x);
float px_exp2f(float x);
long double px_exp2l(long double x);
float px_expf(float x);
long double px_expl(long double x);
double px_expm1(double x);
float px_expm1f(float x);
long double px_expm1l(long double x);
double px_fabs(double x);
float px_fabsf(float x);
long double px_fabsl(long double x);
double px_fdim(double x, double y);
float px_fdimf(float x, float y);
long double px_fdiml(long double x, long double y);
double px_floor(double x);
float px_floorf(float x);
long double px_floorl(long double x);
double px_fma(double x, double y, double z);
float px_fmaf(float x, float y, float z);
long double px_fmal(long double x, long double y, long double z);
double px_fmax(double x, double y);
float px_fmaxf(float x, float y);
long double px_fmaxl(long double x, long double y);
double px_fmin(double x, double y);
float px_fminf(float x, float y);
long double px_fminl(long double x, long double y);
double px_fmod(double x, double y);
float px_fmodf(float x, float y);
long double px_fmodl(long double x, long double y);
double px_frexp(double x, int *exp);
float px_frexpf(float x, int *exp);
long double px_frexpl(long double x, int *exp);
double px_hypot(double x, double y);
float px_hypotf(float x, float y);
long double px_hypotl(long double x, long double y);
int px_ilogb(double x);
int px_ilogbf(float x);
int px_ilogbl(long double x);
double px_j0(double x);
double px_j1(double x);
double px_jn(int n, double x);
double px_ldexp(double x, int n);
float px_ldexpf(float x, int n);
long double px_ldexpl(long double x, int n);
double px_lgamma(double x);
float px_lgammaf(float x);
long double px_lgammal(long double x);
long long px_llrint(double x);
long long px_llrintf(float x);
long long px_llrintl(long double x);
long long px_llround(double x);
long long px_llroundf(float x);
long long px_llroundl(long double x);
double px_log(double x);
double px_log10(double x);
float px_log10f(float x);
long double px_log10l(long double x);
double px_log1p(double x);
float px_log1pf(float x);
long double px_log1pl(long double x);
double px_log2(double x);
float px_log2f(float x);
long double px_log2l(long double x);
double px_logb(double x);
float px_logbf(float x);
long double px_logbl(long double x);
float px_logf(float x);
long double px_logl(long double x);
long px_lrint(double x);
long px_lrintf(float x);
long px_lrintl(long double x);
long px_lround(double x);
long px_lroundf(float x);
long px_lroundl(long double x);
double px_modf(double x, double *ipart);
float px_modff(float x, float *ipart);
long double px_modfl(long double x, long double *ipart);
double px_nan(const char *tag);
float px_nanf(const char *tag);
long double px_nanl(const char *tag);
double px_nearbyint(double x);
float px_nearbyintf(float x);
long double px_nearbyintl(long double x);
double px_nextafter(double x, double y);
float px_nextafterf(float x, float y);
long double px_nextafterl(long double x, long double y);
double px_nexttoward(double x, long double y);
float px_nexttowardf(float x, long double y);
long double px_nexttowardl(long double x, long double y);
double px_pow(double x, double y);
float px_powf(float x, float y);
long double px_powl(long double x, long double y);
double px_remainder(double x, double y);
float px_remainderf(float x, float y);
long double px_remainderl(long double x, long double y);
double px_remquo(double x, double y, int *quo);
float px_remquof(float x, float y, int *quo);
long double px_remquol(long double x, long double y, int *quo);
double px_rint(double x);
float px_rintf(float x);
long double px_rintl(long double x);
double px_round(double x);
float px_roundf(float x);
long double px_roundl(long double x);
double px_scalbln(double x, long n);
float px_scalblnf(float x, long n);
long double px_scalblnl(long double x, long n);
double px_scalbn(double x, int n);
float px_scalbnf(float x, int n);
long double px_scalbnl(long double x, int n);
double px_sin(double x);
float px_sinf(float x);
double px_sinh(double x);
float px_sinhf(float x);
long double px_sinhl(long double x);
long double px_sinl(long double x);
double px_sqrt(double x);
float px_sqrtf(float x);
long double px_sqrtl(long double x);
double px_tan(double x);
float px_tanf(float x);
double px_tanh(double x);
float px_tanhf(float x);
long double px_tanhl(long double x);
long double px_tanl(long double x);
double px_tgamma(double x);
float px_tgammaf(float x);
long double px_tgammal(long double x);
double px_trunc(double x);
float px_truncf(float x);
long double px_truncl(long double x);
double px_y0(double x);
double px_y1(double x);
double px_yn(int n, double x);

#endif
/* Classification and quiet comparison (macros in <math.h>). */
#ifndef PX_MATH_CLASSIFY
#define PX_MATH_CLASSIFY

int px_classify_f(float x);
int px_classify_d(double x);
int px_classify_l(long double x);
int px_signbit_f(float x);
int px_signbit_d(double x);
int px_signbit_l(long double x);

#define PX_BY_TYPE(x, f) _Generic((x), float: f##_f, long double: f##_l, default: f##_d)(x)
#define px_fpclassify(x) PX_BY_TYPE(x, px_classify)
#define px_signbit(x) PX_BY_TYPE(x, px_signbit)
#define px_isnan(x) (px_fpclassify(x) == FP_NAN)
#define px_isinf(x) (px_fpclassify(x) == FP_INFINITE)
#define px_isfinite(x) (px_fpclassify(x) != FP_NAN && px_fpclassify(x) != FP_INFINITE)
#define px_isnormal(x) (px_fpclassify(x) == FP_NORMAL)

#define px_isunordered(x, y) (px_isnan(x) || px_isnan(y))
#define px_isgreater(x, y) (!px_isunordered(x, y) && (x) > (y))
#define px_isgreaterequal(x, y) (!px_isunordered(x, y) && (x) >= (y))
#define px_isless(x, y) (!px_isunordered(x, y) && (x) < (y))
#define px_islessequal(x, y) (!px_isunordered(x, y) && (x) <= (y))
#define px_islessgreater(x, y) (!px_isunordered(x, y) && ((x) < (y) || (x) > (y)))

#endif
