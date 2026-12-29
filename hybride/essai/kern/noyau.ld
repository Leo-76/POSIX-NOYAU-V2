ENTRY(_start)
SECTIONS {
    . = 1M;
    .text : { KEEP(*(.multiboot)) *(.text*) }
    .rodata : ALIGN(16) { *(.rodata*) }
    .data : ALIGN(4096) { *(.data*) }
    .bss : ALIGN(4096) { *(COMMON) *(.bss*) }
    fin_noyau = .;
    ASSERT(fin_noyau < 16M, "le noyau deborde sur la memoire geree par le buddy")
    /DISCARD/ : { *(.note*) *(.comment) *(.eh_frame) }
}
