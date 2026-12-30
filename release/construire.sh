#!/bin/sh
# Fabrique build/posix-noyau.iso (GRUB, demarrage BIOS et UEFI) a partir de build/noyau.elf
# et du noyau hybride (BIOS seulement).
# Utilise grub-mkrescue s'il existe, sinon un conteneur Debian jetable.
set -e
cd "$(dirname "$0")/.."
rm -rf build/isodir
mkdir -p build/isodir/boot/grub
cp build/noyau.elf build/isodir/boot/
cp hybride/build/noyau.elf build/isodir/boot/hybride.elf
cp stand/grub.cfg build/isodir/boot/grub/
if command -v grub-mkrescue >/dev/null 2>&1; then
    grub-mkrescue -o build/posix-noyau.iso build/isodir
else
    docker run --rm -v "$PWD/build":/b debian:13 sh -c 'apt-get update -qq && apt-get install -y -qq --no-install-recommends grub-pc-bin grub-efi-amd64-bin grub-common xorriso mtools >/dev/null 2>&1 && grub-mkrescue -o /b/posix-noyau.iso /b/isodir >/dev/null 2>&1'
fi
ls -l build/posix-noyau.iso
