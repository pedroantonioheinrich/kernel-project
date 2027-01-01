OUTPUT_FORMAT(elf64-x86-64)
ENTRY(furya64_prova_c)
SECTIONS {
    . = 0;
    .text : { KEEP(*(.text.entrada64)) *(.text*) }
    .rodata : { *(.rodata*) }
    .data : { *(.data*) *(.got*) }
    .bss : { *(.bss*) *(COMMON) }
    /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
    ASSERT(SIZEOF(.text) > 0, "Carga C64 vazia")
    ASSERT(furya64_prova_c == 0, "Entrada C64 precisa ser o byte inicial")
    ASSERT(SIZEOF(.data) == 0 && SIZEOF(.bss) == 0, "Carga plana sem estado global")
}
