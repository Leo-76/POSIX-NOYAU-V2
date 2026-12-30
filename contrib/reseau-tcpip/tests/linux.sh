#!/bin/sh
# Essai face a la pile de Linux, par une interface TAP. Demande sudo ; a lancer apres "make".
# Usage : sh tests/linux.sh [pourcentage_de_pertes]
set -e
cd "$(dirname "$0")/.."
T=pile0
D=$(mktemp -d)
nettoie() {
    [ -z "$PID" ] || kill "$PID" 2>/dev/null || true
    sudo ip link del "$T" 2>/dev/null || true
    rm -rf "$D"
}
trap nettoie EXIT
sudo ip tuntap add dev "$T" mode tap user "$(id -un)"
sudo ip addr add 10.9.0.1/24 dev "$T"
sudo ip link set "$T" up
./pile tap "$T" 10.9.0.2 &
PID=$!
sleep 1
# pertes sur les paquets de Linux vers la pile
[ -z "$1" ] || sudo tc qdisc add dev "$T" root netem loss "$1%"

ping -c 3 10.9.0.2 || [ -n "$1" ]
ping -c 1 -s 20000 10.9.0.2 || [ -n "$1" ]                     # fragmentation
head -c 2000000 /dev/urandom > "$D/envoi"
nc -N -w 30 10.9.0.2 7 < "$D/envoi" > "$D/retour"
cmp "$D/envoi" "$D/retour" && echo "TCP : 2 000 000 octets identiques"
printf 'GET / HTTP/1.0\r\n\r\n' | nc -w 5 10.9.0.2 80
echo "essai face a Linux termine"
