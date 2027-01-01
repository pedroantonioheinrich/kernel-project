ENTRY(_start)
PHDRS { codigo PT_LOAD FLAGS(5); dados PT_LOAD FLAGS(6); }
SECTIONS {
 . = 0x40020000;
 .text : { KEEP(*(.inicio)) *(.text*) *(.rodata*) } :codigo
 . = ALIGN(4096);
 .data : { *(.data*) } :dados
 .bss : { *(.bss*) *(COMMON) } :dados
 /DISCARD/ : { *(.comment) *(.eh_frame*) *(.note*) }
}
