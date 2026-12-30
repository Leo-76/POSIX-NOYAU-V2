/* <setjmp.h>; every function is prefixed with px_. */
#ifndef PX_SETJMP_H
#define PX_SETJMP_H

#include <signal.h>

typedef struct px_jmp_state {
    unsigned long registers[8];
    int saved;
    sigset_t mask;
} px_jmp_buf[1], px_sigjmp_buf[1];

__attribute__((returns_twice)) int px_setjmp(px_jmp_buf env);
__attribute__((returns_twice)) int px_sigsetjmp(px_sigjmp_buf env, int savemask);
_Noreturn void px_longjmp(px_jmp_buf env, int value);
_Noreturn void px_siglongjmp(px_sigjmp_buf env, int value);

#endif
