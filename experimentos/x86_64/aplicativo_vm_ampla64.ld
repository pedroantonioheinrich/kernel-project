OUTPUT_FORMAT(elf64-x86-64)
ENTRY(_start)
PHDRS {
  texto PT_LOAD FILEHDR PHDRS FLAGS(5);
  leitura PT_LOAD FLAGS(4);
  alta PT_LOAD FLAGS(5);
  dados PT_LOAD FLAGS(6);
}
SECTIONS {
  . = 0x400000 + SIZEOF_HEADERS;
  .text : { KEEP(*(.text.entrada64)) *(.text) } :texto
  . = 0x5ff000;
  .rodata : { KEEP(*(.rodata.cruzada)) *(.rodata*) } :leitura
  . = 0x700000;
  .text.alta : { KEEP(*(.text.alta)) *(.text*) } :alta
  . = 0x800000;
  .data : { KEEP(*(.data.inicial)) *(.data*) } :dados
  .bss ALIGN(4096) : { *(.bss*) *(COMMON) } :dados
  /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
