#!/bin/sh
# Compile le Linux de vendor/linux (hors des sources) et le demarre sous QEMU avec init.c.
# Il faut gcc, flex, bison, bc, cpio, libelf, libssl et qemu-system-x86_64.
# usage : ./boot-linux.sh [dossier de compilation]
set -eu
ICI=$(cd "$(dirname "$0")" && pwd)
B=${1:-$ICI/../build/linux}
mkdir -p "$B/racine/proc" "$B/racine/dev"
B=$(cd "$B" && pwd)
make -C "$ICI/linux" O="$B" defconfig
make -C "$ICI/linux" O="$B" -j"$(nproc)" bzImage
gcc -static -O2 -Wall -o "$B/racine/init" "$ICI/init.c"
(cd "$B/racine" && find . | cpio -o -H newc -R 0:0) | gzip > "$B/initrd.gz"
timeout 120 qemu-system-x86_64 -m 512 -kernel "$B/arch/x86/boot/bzImage" -initrd "$B/initrd.gz" \
    -append "console=ttyS0 panic=-1" -nographic -no-reboot
