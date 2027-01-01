ENTRY(_start)
SECTIONS {
  . = 0x40000000;
  .texto : { KEEP(*(.inicio)) *(.text*) *(.rodata*) }
  .dados : { *(.data*) *(.bss*) *(COMMON) }
  ASSERT(SIZEOF(.dados) == 0, "Aplicativo experimental: use dados locais ou a pagina de dados")
  ASSERT(SIZEOF(.texto) <= 4096, "Codigo maior que uma pagina")
  /DISCARD/ : { *(.comment) *(.eh_frame*) *(.note*) }
}
