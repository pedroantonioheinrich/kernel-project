#!/bin/sh
# ISO só do laboratório x64: inclui um arquivo local como módulo Multiboot.
set -eu
kernel="$1"; saida="$2"; modulo="$3"
pasta="$(dirname "$saida")/iso-modulo"
mkdir -p "$pasta/boot/grub"
cp "$kernel" "$pasta/boot/kernel.bin"
cp "$modulo" "$pasta/boot/libc.so.6"
{ printf '%s\n' 'search --file --set=root /boot/kernel.bin' 'multiboot /boot/kernel.bin' 'module /boot/libc.so.6'; if [ "${4:-}" = --duplo ]; then printf '%s\n' 'module /boot/libc.so.6'; fi; printf '%s\n' 'boot'; } > "$pasta/boot/grub/grub.cfg"
grub2-mkimage -O i386-pc-eltorito -p /boot/grub -c "$pasta/boot/grub/grub.cfg" -o "$pasta/boot/grub/eltorito.img" biosdisk iso9660 normal multiboot search search_fs_file configfile echo
genisoimage -quiet -V FURYA64_MODULO -R -b boot/grub/eltorito.img -no-emul-boot -boot-load-size 4 -boot-info-table -o "$saida" "$pasta"
