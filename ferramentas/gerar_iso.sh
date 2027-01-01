#!/usr/bin/env sh
# Gera uma ISO BIOS/GRUB sem depender de xorriso. Não acessa discos físicos.
set -eu
binario="$1"
saida="$2"
resolucao="${3:-800x600x32}"
case "$resolucao" in
    800x600x32|1024x768x32|1920x1080x32) ;;
    *) printf '%s\n' 'Resolução inválida' >&2; exit 1 ;;
esac
if [ "$resolucao" = 1920x1080x32 ]; then
    pasta="$(dirname "$saida")/iso-fhd"
elif [ "$resolucao" = 1024x768x32 ]; then
    pasta="$(dirname "$saida")/iso-hd"
else
    pasta="$(dirname "$saida")/iso"
fi
mkdir -p "$pasta/boot/grub"
cp "$binario" "$pasta/boot/kernel.bin"
printf '%s\n' 'echo Furya OS - iniciando' 'search --file --set=root /boot/kernel.bin' 'insmod all_video' "set gfxpayload=$resolucao" 'multiboot /boot/kernel.bin' 'boot' > "$pasta/boot/grub/grub.cfg"
grub2-mkimage -O i386-pc-eltorito -p /boot/grub -c "$pasta/boot/grub/grub.cfg" \
  -o "$pasta/boot/grub/eltorito.img" biosdisk iso9660 normal multiboot all_video search search_fs_file configfile echo
genisoimage -quiet -V FURYA_OS -R -b boot/grub/eltorito.img -no-emul-boot -boot-load-size 4 -boot-info-table -o "$saida" "$pasta"
printf 'Imagem de inicialização: %s\n' "$saida"
