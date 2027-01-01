OUTPUT_FORMAT(elf64-x86-64)
ENTRY(carregar_elf64)
SECTIONS {
    . = 0;
    .text : { KEEP(*(.text.entrada64)) *(.text*) }
    .rodata : { *(.rodata*) }
    .data : { *(.data*) *(.got*) }
    .bss : { *(.bss*) *(COMMON) }
    /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
    ASSERT(carregar_elf64 == 0, "Entrada do carregador precisa ser o byte inicial")
    ASSERT(SIZEOF(.data)==0 && SIZEOF(.bss)==0, "Carregador sem estado global")
}
