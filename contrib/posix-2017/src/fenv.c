/* <fenv.h> for x86-64: keeps the x87 and SSE control/status words in step. */
#include <fenv.h>
#include <string.h>
static unsigned mxcsr(void) { unsigned v; __asm__ volatile("stmxcsr %0" : "=m"(v)); return v; }
static void setmxcsr(unsigned v) { __asm__ volatile("ldmxcsr %0" : : "m"(v)); }
static unsigned short x87sw(void) { unsigned short v; __asm__ volatile("fnstsw %0" : "=m"(v)); return v; }
typedef struct { unsigned short cw, pad1, sw, pad2; unsigned tail[5]; } Env87;
static void x87clear(int ex) { Env87 e; __asm__ volatile("fnstenv %0" : "=m"(e)); e.sw &= (unsigned short)~ex; __asm__ volatile("fldenv %0" : : "m"(e)); }

int feclearexcept(int ex) { ex &= FE_ALL_EXCEPT; x87clear(ex); setmxcsr(mxcsr() & ~(unsigned)ex); return 0; }
int fetestexcept(int ex) { return (int)((mxcsr() | x87sw()) & (unsigned)ex & FE_ALL_EXCEPT); }
int feraiseexcept(int ex) { setmxcsr(mxcsr() | (unsigned)(ex & FE_ALL_EXCEPT)); return 0; }
int fegetexceptflag(fexcept_t *f, int ex) { *f = (fexcept_t)fetestexcept(ex); return 0; }
int fesetexceptflag(const fexcept_t *f, int ex) {
    ex &= FE_ALL_EXCEPT;
    x87clear(ex);
    setmxcsr((mxcsr() & ~(unsigned)ex) | (*f & (unsigned)ex));
    return 0;
}
int fegetround(void) { return (int)(mxcsr() >> 3 & 0xc00); }
int fesetround(int r) {
    if (r & ~0xc00) return 1;
    unsigned short cw;
    __asm__ volatile("fnstcw %0" : "=m"(cw));
    cw = (unsigned short)((cw & ~0xc00) | r);
    __asm__ volatile("fldcw %0" : : "m"(cw));
    setmxcsr((mxcsr() & ~0x6000u) | (unsigned)r << 3);
    return 0;
}
int fegetenv(fenv_t *e) {
    __asm__ volatile("fnstenv %0" : "=m"(*e));
    __asm__ volatile("fldenv %0" : : "m"(*e));      /* fnstenv masks exceptions */
    e->__mxcsr = mxcsr();
    return 0;
}
int fesetenv(const fenv_t *e) {
    if (e == FE_DFL_ENV) { __asm__ volatile("fninit"); setmxcsr(0x1f80); return 0; }
    __asm__ volatile("fldenv %0" : : "m"(*e));
    setmxcsr(e->__mxcsr);
    return 0;
}
int feholdexcept(fenv_t *e) { fegetenv(e); feclearexcept(FE_ALL_EXCEPT); setmxcsr(mxcsr() | 0x1f80); return 0; }
int feupdateenv(const fenv_t *e) { int ex = fetestexcept(FE_ALL_EXCEPT); fesetenv(e); feraiseexcept(ex); return 0; }
