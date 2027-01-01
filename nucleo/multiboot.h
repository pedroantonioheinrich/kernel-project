#ifndef INFORMACAO_MULTIBOOT_H
#define INFORMACAO_MULTIBOOT_H
#include "comum.h"
typedef struct __attribute__((packed)) {
    uint32_t flags,mem_lower,mem_upper,boot_device,cmdline,mods_count,mods_addr,syms[4];
    uint32_t mmap_length,mmap_addr,drives_length,drives_addr,config_table,boot_loader_name,apm_table,vbe_control_info,vbe_mode_info;
    uint16_t vbe_mode,vbe_interface_seg,vbe_interface_off,vbe_interface_len;
    uint64_t framebuffer_addr;
    uint32_t framebuffer_pitch,framebuffer_width,framebuffer_height;
    uint8_t framebuffer_bpp,framebuffer_type;
    uint8_t cor_rgb[8]; /* Alguns carregadores alinham a união de cores em 4 bytes. */
} informacao_multiboot;
#endif
