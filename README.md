# POSIX-NOYAU-V2

## Démarrer

L'image ISO est jointe aux [releases](https://github.com/Leo-76/POSIX-NOYAU-V2/releases). Elle démarre en
BIOS et en UEFI, dans une machine virtuelle x86_64 (essayée sous QEMU seulement) :

```bash
qemu-system-x86_64 -m 256 -cdrom posix-noyau.iso
```

Pour garder des fichiers et avoir un échange sur disque, ajouter un disque **vierge** (IDE, SATA ou NVMe) d'au moins
16 Mo : il est formaté au premier démarrage et monté sur `/disque`. Un disque dont le premier Mo n'est pas vide
est laissé intact.

```bash
truncate -s 256M disque.img
qemu-system-x86_64 -m 256 -cdrom posix-noyau.iso -boot d -drive file=disque.img,format=raw,if=ide
```

Dans le système : `ls /bin` (les commandes), `cat /etc/aide`, `c17 -o tri /usr/share/exemples/tri.c`, `python`, `essais`, `etat` (mémoire et échange),
`zprint`, `cpustat`, `kenv` (tables, processeur et variables du noyau), `arret`.

Avec une carte Intel 82540EM (celle de QEMU) ou Realtek RTL8111/8168, l'adresse réseau est demandée au démarrage
(DHCP). Le pilote Realtek n'a été essayé sur une vraie machine qu'avec POSIX-NOYAU-V1.

Pour construire depuis les sources, sous Linux x86_64 avec gcc : `make CROSS=`, puis `make iso CROSS=`
(grub-mkrescue et xorriso, ou Docker). `make test CROSS=` lance les essais sous QEMU.

## Organisation

    sys/            noyau : amd64 (démarrage, interruptions), kern, vm, fs, net, netinet, dev, bsd, osfmk,
                    libkern, crypto, compat/linux, sys (k.h) ; noms repris du sys/ de FreeBSD
    sys/compat/     les appels à la manière de Linux (compat/README)
    sys/bsd/        code noyau à la manière de BSD (voir son README), écrit ici ; ce noyau n'est compatible binaire ni
                    avec BSD, ni avec XNU, ni avec Linux
    sys/osfmk/      appels Mach à la manière de XNU
    hybride/        ce qui vient du noyau hybride : etat, et l'échange sur disque (voir son README)
    bin/            test, sh, psh (second shell), et boite qui réunit les utilitaires
    sbin/           init, disques, rcorder
    usr.bin/        newgrp, outils de développement, c17, as, ld, vi, réseau, commandes à la manière de la V7, pdp11...,
                    fmt, install, getent et les autres outils listés dans docs/commandes.md
    gnu/ xnu/ bsd/  commandes à la manière de GNU, de Darwin et de BSD (code à nous)
    games/          jeux sur terminal
    share/          pages de manuel, fuseaux horaires, locales, claviers
    usr.sbin/       planif (at, batch, crontab, cron), compta, pciconf, mtree, sysrc, periodic, newsyslog
    lib/            libc (avec crt0 et le script d'édition des liens), libm, libl, liby, libauth, libcodec, libjson,
                    libini, libreseau, libson, libv7, libutil, libsbuf, libmd, libexecinfo,
                    libcalendar, libfetch
    include/        en-têtes ; abi.h est partagé avec le noyau (numéros d'appels et de signaux, structures)
    etc/            fichiers installés dans /etc au démarrage
    stand/          configuration du chargeur de démarrage
    docs/           ce qui est fait, le shell, les essais
    share/mk/       règles communes de construction
    release/        fabrication de l'ISO
    tools/          scripts de construction
    crypto/         primitives de chiffrement (pédagogiques, non auditées)
    secure/         chiffre, et comment le construire
    packages/       paquet
    exemples/       programmes C à compiler dans le système avec c17 (installés dans /usr/share/exemples)
    tests/          programmes d'essai et pilotes QEMU
    libexec/        getty, atrun, fingerd, mail.local (installés dans /usr/libexec)
    rescue/         commandes de secours (/rescue), refaites des sources de bin/ et sbin/
    cddl/           dtrace, comptage des appels système ; code à nous sous licence MIT, pas sous CDDL
    targets/        cibles de construction : amd64, iso, test
    contrib/        dépôts annexes du même auteur, avec leur propre construction (voir son README)

Chaque commande et chaque bibliothèque a son dossier et son Makefile (`make -C bin/sh`). Les en-têtes
communs à plusieurs commandes d'un groupe sont à la racine du groupe.

La bibliothèque, le noyau, `boite`, `sh`, `vi` et `c17` sont découpés en petits fichiers d'après leurs
fonctions : `lib/libc/<thème>.c` inclut dans l'ordre les fichiers de `lib/libc/<thème>/`, et de même dans `sys/`.
Ces fragments ne se compilent pas seuls.

Les appels passent par `int 0x80` avec les registres 64 bits ; des binaires Linux ne tournent pas
pour autant sur ce noyau.


## Licence

MIT, voir [LICENSE](LICENSE). Les suites de tests citées (posixtestsuite, etc.) ne sont pas incluses et gardent
leurs propres licences. POSIX est une marque de l'IEEE.

Aucun code de Linux ni d'Apple n'est dans les fichiers actuels. D'anciens commits contiennent des sources
officielles (`sys/hybride/vendor/`) : le noyau Linux, sous GPL-2.0, et XNU, sous Apple Public Source License.
La licence MIT ne les couvre pas.
