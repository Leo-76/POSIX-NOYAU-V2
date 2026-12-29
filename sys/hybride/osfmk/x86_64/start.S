/* Amorcage Multiboot 1 (qemu -kernel) : mode protege 32 bits -> mode long 64 bits.
 * Projection initiale : 0-1 Gio a l'identique (supervision), 3-4 Gio sans cache (registres des cartes). */
.section .multiboot
.align 4
.long 0x1BADB002
.long 0x00000002                        /* demande la carte memoire */
.long -(0x1BADB002 + 0x00000002)

.section .bss
.align 4096
.global pdpt_noyau, pd_noyau, pd_mmio
pml4_amorce: .skip 4096
pdpt_noyau:  .skip 4096
pd_noyau:    .skip 4096
pd_mmio:     .skip 4096
.align 16
.skip 32768
.global pile_amorce
pile_amorce:

.section .rodata
.align 8
gdt_amorce:
    .quad 0
    .quad 0x00AF9A000000FFFF            /* code 64 bits */
    .quad 0x00CF92000000FFFF            /* donnees */
gdt_amorce_ptr:
    .word . - gdt_amorce - 1
    .long gdt_amorce

.section .text
.code32
.global _start
_start:
    cli
    cld
    mov %eax, %esi                      /* magie multiboot */
    mov %ebx, %ebp                      /* structure multiboot */
    mov $pile_amorce, %esp

    xor %ecx, %ecx
1:  mov %ecx, %eax
    shl $21, %eax
    mov %eax, %edx
    or $0x83, %eax                      /* page de 2 Mo, presente, ecriture */
    mov %eax, pd_noyau(,%ecx,8)
    or $0xC000009B, %edx                /* 3 Gio + i*2 Mo, sans cache */
    mov %edx, pd_mmio(,%ecx,8)
    inc %ecx
    cmp $512, %ecx
    jb 1b

    mov $pd_noyau, %eax
    or $3, %eax
    mov %eax, pdpt_noyau
    mov $pd_mmio, %eax
    or $3, %eax
    mov %eax, pdpt_noyau + 3 * 8
    mov $pdpt_noyau, %eax
    or $7, %eax
    mov %eax, pml4_amorce

    mov %cr4, %eax
    or $0x20, %eax                      /* PAE */
    mov %eax, %cr4
    mov $pml4_amorce, %eax
    mov %eax, %cr3
    mov $0xC0000080, %ecx               /* EFER.LME */
    rdmsr
    or $0x100, %eax
    wrmsr
    mov %cr0, %eax
    or $0x80010000, %eax                /* pagination et protection en ecriture */
    mov %eax, %cr0
    lgdt gdt_amorce_ptr
    ljmp $0x08, $long64

.code64
long64:
    mov $0x10, %ax
    mov %ax, %ds
    mov %ax, %es
    mov %ax, %ss
    xor %ax, %ax
    mov %ax, %fs
    mov %ax, %gs
    mov $pile_amorce, %rsp
    mov %esi, %edi                      /* kmain(magie, info) */
    mov %ebp, %esi
    call kmain
2:  cli
    hlt
    jmp 2b
