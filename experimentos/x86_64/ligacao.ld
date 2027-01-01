OUTPUT_FORMAT(elf32-i386)
ENTRY(_start)
SECTIONS {
    . = 1M;
    .multiboot : { KEEP(*(.multiboot)) }
    .text : { *(.text*) }
    .rodata : { *(.rodata*) }
    .data ALIGN(4096) : { *(.data*) }
    .usuario_texto ALIGN(4096) : { *(.usuario_texto) }
    .bss ALIGN(4096) : { *(.bss*) *(COMMON) }
    kernel_fim64 = .;
    ASSERT(SIZEOF(.usuario_texto) == 4096, "Pagina de usuario precisa ser exclusiva")
    ASSERT(. < 2M, "Laboratorio precisa caber na primeira pagina supervisor")
}
