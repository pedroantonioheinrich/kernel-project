ENTRY(_start)
PHDRS { codigo PT_LOAD FLAGS(5); dados PT_LOAD FLAGS(6); }
SECTIONS {
 . = 0x40020000;
 .text : { KEEP(*(.inicio)) *(.text*) *(.rodata*) } :codigo
 . = ALIGN(4096);
 inicio_dados_lp = .;
 .data : { BYTE(0); *(.data*) } :dados
 .bss : { *(.bss*) *(COMMON) } :dados
 fim_dados_lp = .;
 ASSERT(fim_dados_lp <= 0x40120000, "Programa P excede a imagem ELF de 1 MiB")
 /DISCARD/ : { *(.comment) *(.eh_frame*) *(.note*) *(.init_array*) *(.fini_array*) }
}
