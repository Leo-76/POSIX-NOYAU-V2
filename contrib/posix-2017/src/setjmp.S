/* <setjmp.h> for x86-64 System V. jmp_buf: rbx rbp r12 r13 r14 r15 rsp rip, saved-mask flag at 64,
 * mask at 72 (the C library's jmp_buf is larger than this). rbp, rsp and rip are mangled with the
 * thread's pointer guard exactly as the host C library does, because pthread_cleanup_push records its
 * jump buffer with __sigsetjmp and the host's thread unwinder resumes from it. */
#define MANGLE(reg) xor %fs:0x30, reg; rol $17, reg
#define DEMANGLE(reg) ror $17, reg; xor %fs:0x30, reg
    .text
    .globl setjmp
setjmp:
    xor %esi, %esi
    jmp __sigsetjmp
    .globl _setjmp
_setjmp:
    xor %esi, %esi
    .globl __sigsetjmp
__sigsetjmp:
    mov %rbx, 0(%rdi)
    mov %rbp, %rdx
    MANGLE(%rdx)
    mov %rdx, 8(%rdi)
    mov %r12, 16(%rdi)
    mov %r13, 24(%rdi)
    mov %r14, 32(%rdi)
    mov %r15, 40(%rdi)
    lea 8(%rsp), %rdx
    MANGLE(%rdx)
    mov %rdx, 48(%rdi)
    mov (%rsp), %rdx
    MANGLE(%rdx)
    mov %rdx, 56(%rdi)
    movl %esi, 64(%rdi)
    test %esi, %esi
    jz 1f
    /* rt_sigprocmask(SIG_BLOCK, NULL, &buf->mask, 8) */
    lea 72(%rdi), %rdx
    xor %esi, %esi
    xor %edi, %edi
    mov $8, %r10
    mov $14, %eax
    syscall
1:  xor %eax, %eax
    ret

    .globl longjmp
    .globl _longjmp
    .globl siglongjmp
longjmp:
_longjmp:
siglongjmp:
    mov %rdi, %r8
    mov %esi, %r9d
    cmpl $0, 64(%r8)
    jz 1f
    mov $2, %edi            /* SIG_SETMASK */
    lea 72(%r8), %rsi
    xor %edx, %edx
    mov $8, %r10
    mov $14, %eax
    syscall
1:  mov %r9d, %eax
    test %eax, %eax
    jnz 2f
    inc %eax
2:  mov 0(%r8), %rbx
    mov 8(%r8), %rbp
    DEMANGLE(%rbp)
    mov 16(%r8), %r12
    mov 24(%r8), %r13
    mov 32(%r8), %r14
    mov 40(%r8), %r15
    mov 48(%r8), %rdx
    DEMANGLE(%rdx)
    mov %rdx, %rsp
    mov 56(%r8), %rdx
    DEMANGLE(%rdx)
    jmp *%rdx
    .section .note.GNU-stack,"",@progbits
