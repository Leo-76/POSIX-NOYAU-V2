# PILE-TCPIP

Une pile TCP/IP écrite en C à partir des RFC, qui tourne comme un programme ordinaire sous Linux.

| Protocole | Référence | Contenu |
|---|---|---|
| Ethernet, ARP | RFC 826 | cache, file d'attente pendant la résolution |
| IPv4 | RFC 791 | somme de contrôle, passerelle, fragmentation et réassemblage |
| ICMP | RFC 792 | écho (ping), protocole ou port injoignable |
| UDP | RFC 768 | écoute et envoi |
| TCP | RFC 9293 | ouverture, fermeture, RST, segments en désordre, fenêtre nulle |
| Retransmission | RFC 6298 | délai calculé sur le temps d'aller-retour, algorithme de Karn |
| Congestion | RFC 5681, 6582 | départ lent, évitement, retransmission rapide, NewReno |

La pile ne fait aucune entrée-sortie : `include/pile.h` reçoit les trames et l'heure, et rend les trames à
émettre. `app/pile.c` la branche sur une interface TAP ou sur le réseau d'une machine QEMU.

## Essayer

```bash
make && make test
```

Face à Linux (demande sudo), avec en option un pourcentage de pertes :

```bash
make && sh tests/linux.sh 5
```

Face au noyau POSIX-NOYAU-V1 sous QEMU, sans droits particuliers :

```bash
make && python3 tests/v1.py ../POSIX-NOYAU-V1/build/noyau.elf
```

`pile` offre l'écho (TCP et UDP, port 7), la décharge (TCP 9) et une page HTTP (TCP 80). `-v` affiche les trames.

## Vérifié le 29 décembre 2026

- `make test` et `make verif` (vérificateurs d'adresses et de comportements indéfinis) : 189/189. Deux piles
  reliées par un câble simulé, avec pertes jusqu'à 10 %, doublons et désordre, et 100 000 trames au hasard.
- `tests/v1.py` : 6/6 face au noyau V1.
- `tests/linux.sh`, sans pertes ajoutées : ping simple et fragmenté, 2 000 000 octets identiques en écho TCP,
  page HTTP.
- `tests/linux.sh 5` (5 % de pertes de Linux vers la pile) : 2 000 000 octets identiques et page HTTP. Le ping
  fragmenté s'est perdu, ce qui arrive environ une fois sur deux : ses 14 fragments doivent tous arriver.

## Limites

- Pas d'IPv6, pas d'options IP.
- TCP : pas d'agrandissement de fenêtre (64 Ko au plus), ni SACK, ni horodatage, ni données urgentes, ni
  Nagle, ni acquittements retardés. Le délai minimal de retransmission est de 200 ms, et non 1 s.
- Les erreurs ICMP reçues ne sont pas signalées à UDP ni à TCP.
- **Pas faite pour un réseau hostile** : numéros de séquence initiaux prévisibles (pas de RFC 6528), ARP sans
  protection contre l'usurpation, pas de défense contre l'inondation de SYN.
- Un seul fil d'exécution ; tailles fixes (32 connexions TCP, 8 ports en écoute, 4 réassemblages).
