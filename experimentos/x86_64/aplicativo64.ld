OUTPUT_FORMAT(elf64-x86-64)
ENTRY(_start)
PHDRS {
    texto PT_LOAD FLAGS(5);
    dados PT_LOAD FLAGS(6);
}
SECTIONS {
    . = 0x400000;
    .text : { KEEP(*(.text.entrada64)) *(.text*) *(.rodata*) } :texto
    ASSERT(. <= 0x401000, "Codigo excede uma pagina")
    . = 0x402000;
    .data : { KEEP(*(.data.inicial)) *(.data*) } :dados
    .bss : { *(.bss*) *(COMMON) } :dados
    ASSERT(. <= 0x403000, "Dados excedem uma pagina")
    /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
