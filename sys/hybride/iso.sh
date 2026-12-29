#!/bin/sh
# Fabrique un ISO CD amorcable (BIOS) avec un menu pour le noyau d'essai.
# usage : ./iso.sh [dossier de compilation du noyau d'essai]    (appele par « make iso »)
# Il faut grub-mkrescue (modules i386-pc), xorriso et mtools.
set -eu
ICI=$(cd "$(dirname "$0")" && pwd)
B=$(cd "${1:-$ICI/build}" && pwd)
rm -rf "$B/iso"
mkdir -p "$B/iso/boot/grub"
cp "$B/noyau.elf" "$B/iso/boot/noyau.elf"
cat > "$B/iso/boot/grub/grub.cfg" <<'CFG'
serial --unit=0 --speed=115200
terminal_input console serial
terminal_output console serial
set default=0
set timeout=10
set gfxpayload=text
menuentry "POSIX-NOYAU V2 : noyau d'essai (disque en memoire)" {
    multiboot /boot/noyau.elf noyau ramdisque
}
menuentry "POSIX-NOYAU V2 : noyau d'essai, clavier QWERTY" {
    multiboot /boot/noyau.elf noyau ramdisque qwerty
}
menuentry "POSIX-NOYAU V2 : noyau d'essai AVEC DISQUE (formate le 1er disque IDE inconnu)" {
    multiboot /boot/noyau.elf noyau
}
CFG
grub-mkrescue -d /usr/lib/grub/i386-pc -o "$B/posix-noyau-v2.iso" "$B/iso"
echo "ISO : $B/posix-noyau-v2.iso"
