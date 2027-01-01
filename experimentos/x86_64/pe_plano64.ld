OUTPUT_FORMAT(elf64-x86-64)
ENTRY(pe_plano64)
SECTIONS {
 . = 0; .text : { KEEP(*(.text.entrada64)) *(.text*) } .rodata : { *(.rodata*) }
 .data : { *(.data*) *(.got*) } .bss : { *(.bss*) *(COMMON) }
 /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
 ASSERT(pe_plano64==0,"Entrada planejador PE")
 ASSERT(SIZEOF(.data)==0 && SIZEOF(.bss)==0,"Relocador sem estado global")
}
