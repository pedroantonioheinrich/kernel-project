ENTRY(_start)
SECTIONS {
 . = 1M;
 .multiboot ALIGN(4) : { KEEP(*(.multiboot)) }
 .text ALIGN(4K) : { *(.text*) }
 .rodata ALIGN(4K) : { *(.rodata*) }
 .registro_drivers ALIGN(4) : { inicio_drivers = .; KEEP(*(.registro_drivers)) fim_drivers = .; }
 .data ALIGN(4K) : { *(.data*) }
 .bss ALIGN(4K) : { *(COMMON) *(.bss*) }
 fim_nucleo = .;
 ASSERT(fim_nucleo < 0x02000000, "Nucleo excede a regiao reservada de 32 MiB")
 /DISCARD/ : { *(.comment) *(.eh_frame*) }
}
