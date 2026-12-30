/* <setjmp.h> for x86-64 System V: the callee-saved registers, the stack
 * pointer and the return address. */
#include <signal.h>
#include "px_setjmp.h"

__asm__ (
    ".text\n"
    ".globl px_setjmp\n"
    ".type px_setjmp, @function\n"
    "px_setjmp:\n"
    "    mov %rbx, 0(%rdi)\n"
    "    mov %rbp, 8(%rdi)\n"
    "    mov %r12, 16(%rdi)\n"
    "    mov %r13, 24(%rdi)\n"
    "    mov %r14, 32(%rdi)\n"
    "    mov %r15, 40(%rdi)\n"
    "    lea 8(%rsp), %rax\n"
    "    mov %rax, 48(%rdi)\n"
    "    mov (%rsp), %rax\n"
    "    mov %rax, 56(%rdi)\n"
    "    xor %eax, %eax\n"
    "    ret\n"
    ".size px_setjmp, .-px_setjmp\n"

    ".globl px_longjmp\n"
    ".type px_longjmp, @function\n"
    "px_longjmp:\n"
    "    mov %esi, %eax\n"
    "    test %eax, %eax\n"
    "    jnz 1f\n"
    "    inc %eax\n"                    /* setjmp must not appear to return 0 */
    "1:  mov 0(%rdi), %rbx\n"
    "    mov 8(%rdi), %rbp\n"
    "    mov 16(%rdi), %r12\n"
    "    mov 24(%rdi), %r13\n"
    "    mov 32(%rdi), %r14\n"
    "    mov 40(%rdi), %r15\n"
    "    mov 48(%rdi), %rsp\n"
    "    jmp *56(%rdi)\n"
    ".size px_longjmp, .-px_longjmp\n"

    ".globl px_sigsetjmp\n"
    ".type px_sigsetjmp, @function\n"
    "px_sigsetjmp:\n"
    "    push %rdi\n"
    "    call px_sigjmp_save\n"
    "    pop %rdi\n"
    "    jmp px_setjmp\n"
    ".size px_sigsetjmp, .-px_sigsetjmp\n"
);

void px_sigjmp_save(px_jmp_buf env, int savemask)
{
    env->saved = savemask != 0;
    if (savemask)
        sigprocmask(SIG_SETMASK, 0, &env->mask);
}

_Noreturn void px_siglongjmp(px_sigjmp_buf env, int value)
{
    if (env->saved)
        sigprocmask(SIG_SETMASK, &env->mask, 0);
    px_longjmp(env, value);
}
