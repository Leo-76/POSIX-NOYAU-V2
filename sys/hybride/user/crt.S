.section .text.debut
.global _start
_start:
    and $-16, %rsp
    call main                   /* main(argc, argv) : deja dans rdi, rsi */
    mov %rax, %rdi
    mov $1, %eax                /* SYS_exit */
    int $0x80
1:  jmp 1b
