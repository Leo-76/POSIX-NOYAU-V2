/* <fenv.h>; every function is prefixed with px_. */
#ifndef PX_FENV_H
#define PX_FENV_H

#include <px_fenv_types.h>
#include <fenv.h>

int px_feclearexcept(int excepts);
int px_fegetenv(px_fenv_t *out);
int px_fegetexceptflag(fexcept_t *flags, int excepts);
int px_fegetround(void);
int px_feholdexcept(px_fenv_t *env);
int px_feraiseexcept(int excepts);
int px_fesetenv(const px_fenv_t *env);
int px_fesetexceptflag(const fexcept_t *flags, int excepts);
int px_fesetround(int mode);
int px_fetestexcept(int excepts);
int px_feupdateenv(const px_fenv_t *env);

#endif
