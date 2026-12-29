/* Entrees d'interruption et d'exception, appel systeme (int 0x80), changement de contexte. */
.section .text
.altmacro
.macro ENTREE n
entree\n:
  .if (\n != 8) && (\n < 10 || \n > 14) && (\n != 17)
    pushq $0                            /* pas de code d'erreur materiel */
  .endif
    pushq $\n
    jmp commun
.endm
.macro ADRESSE n
    .quad entree\n
.endm

.set i, 0
.rept 48
    ENTREE %i
    .set i, i+1
.endr
ENTREE 128

commun:
    push %rax
    push %rbx
    push %rcx
    push %rdx
    push %rsi
    push %rdi
    push %rbp
    push %r8
    push %r9
    push %r10
    push %r11
    push %r12
    push %r13
    push %r14
    push %r15
    cld
    mov %rsp, %rdi                      /* trap(struct cadre_trap *) */
    mov %rsp, %rbx
    and $-16, %rsp
    call trap
    mov %rbx, %rsp
.global retour_trap
retour_trap:
    pop %r15
    pop %r14
    pop %r13
    pop %r12
    pop %r11
    pop %r10
    pop %r9
    pop %r8
    pop %rbp
    pop %rdi
    pop %rsi
    pop %rdx
    pop %rcx
    pop %rbx
    pop %rax
    add $16, %rsp
    iretq

/* changer(&ancienne_pile, nouvelle_pile) */
.global changer
changer:
    push %rbp
    push %rbx
    push %r12
    push %r13
    push %r14
    push %r15
    mov %rsp, (%rdi)
    mov %rsi, %rsp
    pop %r15
    pop %r14
    pop %r13
    pop %r12
    pop %rbx
    pop %rbp
    ret

.section .rodata
.align 8
.global vecteurs
vecteurs:
.set i, 0
.rept 48
    ADRESSE %i
    .set i, i+1
.endr
    ADRESSE 128
.noaltmacro
