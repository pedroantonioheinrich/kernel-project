OUTPUT_FORMAT(elf64-x86-64)
ENTRY(brfs64_montar)
SECTIONS {
 . = 0; .text : { KEEP(*(.text.entrada64)) *(.text*) } .rodata : { *(.rodata*) }
 .data : { *(.data*) *(.got*) } .bss : { *(.bss*) *(COMMON) }
 /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
 ASSERT(brfs64_montar==0,"Entrada montador BRFS")
 ASSERT(SIZEOF(.data)==0 && SIZEOF(.bss)==0,"BRFS sem estado global")
}
