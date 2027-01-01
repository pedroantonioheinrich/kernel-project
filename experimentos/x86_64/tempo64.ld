OUTPUT_FORMAT(elf64-x86-64)
ENTRY(tempo_rtc64)
SECTIONS {
 . = 0; .text : { KEEP(*(.text.entrada64)) *(.text*) } .rodata : { *(.rodata*) }
 .data : { *(.data*) *(.got*) } .bss : { *(.bss*) *(COMMON) }
 /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
 ASSERT(tempo_rtc64==0, "Entrada RTC no inicio")
 ASSERT(SIZEOF(.data)==0 && SIZEOF(.bss)==0,"Conversor RTC sem estado")
}
