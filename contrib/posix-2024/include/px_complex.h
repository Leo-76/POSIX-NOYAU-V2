/* <complex.h>; every function is prefixed with px_. */
#ifndef PX_COMPLEX_H
#define PX_COMPLEX_H

#include <complex.h>

double px_cabs(double _Complex z);
float px_cabsf(float _Complex z);
long double px_cabsl(long double _Complex z);
double _Complex px_cacos(double _Complex z);
float _Complex px_cacosf(float _Complex z);
double _Complex px_cacosh(double _Complex z);
float _Complex px_cacoshf(float _Complex z);
long double _Complex px_cacoshl(long double _Complex z);
long double _Complex px_cacosl(long double _Complex z);
double px_carg(double _Complex z);
float px_cargf(float _Complex z);
long double px_cargl(long double _Complex z);
double _Complex px_casin(double _Complex z);
float _Complex px_casinf(float _Complex z);
double _Complex px_casinh(double _Complex z);
float _Complex px_casinhf(float _Complex z);
long double _Complex px_casinhl(long double _Complex z);
long double _Complex px_casinl(long double _Complex z);
double _Complex px_catan(double _Complex z);
float _Complex px_catanf(float _Complex z);
double _Complex px_catanh(double _Complex z);
float _Complex px_catanhf(float _Complex z);
long double _Complex px_catanhl(long double _Complex z);
long double _Complex px_catanl(long double _Complex z);
double _Complex px_ccos(double _Complex z);
float _Complex px_ccosf(float _Complex z);
double _Complex px_ccosh(double _Complex z);
float _Complex px_ccoshf(float _Complex z);
long double _Complex px_ccoshl(long double _Complex z);
long double _Complex px_ccosl(long double _Complex z);
double _Complex px_cexp(double _Complex z);
float _Complex px_cexpf(float _Complex z);
long double _Complex px_cexpl(long double _Complex z);
double px_cimag(double _Complex z);
float px_cimagf(float _Complex z);
long double px_cimagl(long double _Complex z);
double _Complex px_clog(double _Complex z);
float _Complex px_clogf(float _Complex z);
long double _Complex px_clogl(long double _Complex z);
double _Complex px_conj(double _Complex z);
float _Complex px_conjf(float _Complex z);
long double _Complex px_conjl(long double _Complex z);
double _Complex px_cpow(double _Complex x, double _Complex y);
float _Complex px_cpowf(float _Complex x, float _Complex y);
long double _Complex px_cpowl(long double _Complex x, long double _Complex y);
double _Complex px_cproj(double _Complex z);
float _Complex px_cprojf(float _Complex z);
long double _Complex px_cprojl(long double _Complex z);
double px_creal(double _Complex z);
float px_crealf(float _Complex z);
long double px_creall(long double _Complex z);
double _Complex px_csin(double _Complex z);
float _Complex px_csinf(float _Complex z);
double _Complex px_csinh(double _Complex z);
float _Complex px_csinhf(float _Complex z);
long double _Complex px_csinhl(long double _Complex z);
long double _Complex px_csinl(long double _Complex z);
double _Complex px_csqrt(double _Complex z);
float _Complex px_csqrtf(float _Complex z);
long double _Complex px_csqrtl(long double _Complex z);
double _Complex px_ctan(double _Complex z);
float _Complex px_ctanf(float _Complex z);
double _Complex px_ctanh(double _Complex z);
float _Complex px_ctanhf(float _Complex z);
long double _Complex px_ctanhl(long double _Complex z);
long double _Complex px_ctanl(long double _Complex z);

#endif
#ifndef PX_CMPLX
#define PX_CMPLX(x, y) __builtin_complex((double)(x), (double)(y))
#define PX_CMPLXF(x, y) __builtin_complex((float)(x), (float)(y))
#define PX_CMPLXL(x, y) __builtin_complex((long double)(x), (long double)(y))
#endif
