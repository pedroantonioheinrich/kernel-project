OUTPUT_FORMAT(elf64-x86-64)
ENTRY(_start)
PHDRS { texto PT_LOAD FILEHDR PHDRS FLAGS(5); leitura PT_LOAD FLAGS(4); dados PT_LOAD FLAGS(6); }
SECTIONS {
 . = 0x400000 + SIZEOF_HEADERS;
 .text : { KEEP(*(.text.entrada64)) *(.text) . = ALIGN(4096); KEEP(*(.text.segunda)) *(.text*) } :texto
 . = 0x408000; .rodata : { *(.rodata*) } :leitura
 . = 0x410000; .data : { KEEP(*(.data.inicial)) *(.data*) } :dados
 .bss : { *(.bss*) *(COMMON) } :dados
 /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
