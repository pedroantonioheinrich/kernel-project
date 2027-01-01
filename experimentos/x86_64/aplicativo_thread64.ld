OUTPUT_FORMAT(elf64-x86-64)
ENTRY(_start)
PHDRS {
  texto PT_LOAD FILEHDR PHDRS FLAGS(5);
  dados PT_LOAD FLAGS(6);
}
SECTIONS {
  . = 0x400000 + SIZEOF_HEADERS;
  .text : { *(.text*) *(.rodata*) } :texto
  . = ALIGN(4096);
  .data : { *(.data*) } :dados
  .bss ALIGN(4096) : { *(.bss*) *(COMMON) } :dados
  /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
