OUTPUT_FORMAT(elf64-x86-64)
ENTRY(vfs64)
SECTIONS {
    . = 0;
    .text : { KEEP(*(.text.entrada64)) *(.text*) }
    .rodata : { *(.rodata*) }
    /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
