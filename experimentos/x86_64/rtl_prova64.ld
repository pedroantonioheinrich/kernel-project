OUTPUT_FORMAT(elf64-x86-64)
ENTRY(rtl_prova64)
SECTIONS {
 . = 0; .text : { KEEP(*(.text.entrada64)) *(.text*) } .rodata : { *(.rodata*) }
 .data : { *(.data*) *(.got*) } .bss : { *(.bss*) *(COMMON) }
 /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
 ASSERT(rtl_prova64==0, "Entrada RTL64 no início")
 ASSERT(SIZEOF(.data)==0 && SIZEOF(.bss)==0,"Driver RTL64 sem dados externos")
}
