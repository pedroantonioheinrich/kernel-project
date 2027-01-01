ENTRY(_start)
SECTIONS {
 win_iat = 0x00420100;
 win_user_iat = 0x00420180;
 . = 0x00401000;
 .text : { KEEP(*(.inicio)) *(.text*) *(.rodata*) }
 ASSERT(SIZEOF(.text) <= 61440, "Código PE excede 60 KiB")
 . = 0x00410000;
 .data : { *(.data*) *(.bss*) *(COMMON) BYTE(0) }
 ASSERT(SIZEOF(.data) <= 65536, "Dados PE excedem 64 KiB")
 /DISCARD/ : { *(.comment) *(.eh_frame*) *(.note*) }
}
