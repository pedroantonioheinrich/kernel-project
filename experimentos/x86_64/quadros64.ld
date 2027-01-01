OUTPUT_FORMAT(elf64-x86-64)
ENTRY(quadros64)
SECTIONS {
    . = 0;
    .text : { KEEP(*(.text.entrada64)) *(.text*) }
    .rodata : { *(.rodata*) }
    .data : { *(.data*) *(.got*) }
    .bss : { *(.bss*) *(COMMON) }
    /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
    ASSERT(quadros64 == 0, "Entrada do alocador precisa ser byte inicial")
    ASSERT(SIZEOF(.data)==0 && SIZEOF(.bss)==0, "Alocador sem estado global")
}
