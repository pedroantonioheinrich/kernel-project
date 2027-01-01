OUTPUT_FORMAT(elf64-x86-64)
ENTRY(elf_plano64)
SECTIONS {
 . = 0; .text : { KEEP(*(.text.entrada64)) *(.text*) } .rodata : { *(.rodata*) }
 .data : { *(.data*) *(.got*) } .bss : { *(.bss*) *(COMMON) }
 /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
 ASSERT(elf_plano64==0,"Entrada planejador ELF")
 ASSERT(SIZEOF(.data)==0 && SIZEOF(.bss)==0,"Planejador sem estado global")
}
