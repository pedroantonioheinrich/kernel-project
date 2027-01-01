OUTPUT_FORMAT(elf64-x86-64)
ENTRY(brfs64_transacao)
SECTIONS {
  . = 0;
  .text : { KEEP(*(.text.entrada_tx64)) *(.text*) *(.rodata*) }
  /DISCARD/ : { *(.note*) *(.comment) *(.eh_frame*) *(.data*) *(.bss*) }
}
