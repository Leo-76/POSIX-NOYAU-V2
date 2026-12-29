# sys/hybride/ : noyau d’essai

Noyau x86_64 pour QEMU, bâti sur les mécanismes de nos dépôts « à la BSD », avec ce qu'il fallait écrire
pour qu'ils tournent sur la machine. C'est un noyau d'essai, à un seul processeur, sans prétention de
compatibilité avec BSD, POSIX ou Linux.

```bash
make            # build/noyau.elf
make test       # démarre QEMU plusieurs fois et vérifie (port série, disque, réseau)
make lancer     # console dans le terminal (commande arret, ou Ctrl-A puis X)
```

Il faut `x86_64-elf-gcc`, `qemu-system-x86_64` et Python 3. `make lancer` ouvre les ports locaux 8007 (écho)
et 8080 (HTTP).

## Ce qu'il fait

- Amorçage Multiboot 1, mode 64 bits, console série, interruptions (8259), horloge à 100 Hz.
- Pages physiques (buddy), tas du noyau, pagination à la demande, copie à l'écriture, échange sur disque.
- Processus en mode utilisateur, chargement d'ELF, `fork`, `exec`, `wait`, signaux (action par défaut ou
  ignorés), ordonnanceur préemptif pour le mode utilisateur, appels système par `int 0x80`.
- Fichiers ffs sur disque IDE (conservés d'un démarrage à l'autre), `/tmp` et `/dev` en mémoire, tubes,
  sockets locales.
- Terminal (édition de ligne, ^C, ^D) et shell (`|`, `<`, `>`, `>>`, `;`, `&`, `cd`, `exit`).
- Commandes : cat ls echo mkdir rm wc ps kill sleep sync arret etat ping http compat.
- Réseau : carte e1000, ARP, IPv4, ICMP, UDP, TCP ; écho (port 7), HTTP (port 80, `/www/index.html`),
  client TCP, ping. Adresse fixe 10.0.2.15 (réseau « user » de QEMU).

## Appels à la manière de Linux et de XNU

[`linux/`](linux/README.md) et [`xnu/`](xnu/README.md) reprennent `sys/gnu/linux/` et `sys/xnu/`, réécrits
pour ce noyau. `include/compat.h` donne les numéros et les structures ; `kern/compat.c` fait la liaison.
Pour cela le noyau a reçu : des projections anonymes, le masque des signaux, l'état « prêt » des
descripteurs, et les avis de fermeture, de création et de suppression.

## Sources officielles de Linux et de XNU

[`vendor/`](vendor/README.md) les contient, sous leurs licences propres. `vendor/boot-linux.sh` compile et
démarre ce Linux. Le noyau d'essai décrit ici n'en utilise rien.

## D'où vient le code

### Repris tel quel

| Origine | Fichiers |
|---|---|
| BSD43-Mecanismes | `import/bsd43/` : processus, terminal, mbuf (tubes), prise (sockets locales), route |
| BSD-KERNEL-DESIGN | `import/design/` : callout (minuteries), boot (ordre d'initialisation), buddy.c |
| PILE-TCPIP | `import/pile/` : arp, icmp, tcp, udp |
| FUNCTION-POSIX-24 | `import/px/` : fonctions de chaînes, ctype, strtol, qsort, bsearch (préfixe `px_` retiré à la compilation) |

### Adapté (les ajouts sont marqués « NOYAU-ESSAI » ou décrits en tête de fichier)

| Fichier | Changement |
|---|---|
| `bsd43/ordonnanceur` | `ordo_retire`, pour un processus qui meurt |
| `bsd43/allocateur` | 3 Mio au lieu de 256 Kio, `a_taille` pour `realloc` |
| `bsd43/cache` | vrai disque au lieu d'un tableau, vidage dans l'ordre C-LOOK |
| `bsd43/ffs` | montage d'un disque déjà formaté, lecture à une position, parcours d'un répertoire |
| `bsd43/vnode` | recherche par système de fichiers, table de fichiers commune, attente, fermeture |
| `design/buddy.h` | 128 Mio au lieu de 4 |
| `design/clook` | `clook()` extrait de `dev.c` |
| `pile/ip.c`, `pile.c`, `pile.h`, `interne.h` | le saut suivant vient de la table de routage |
| `kern/net.c` | services d'écho et HTTP d'après `PILE-TCPIP/app/pile.c` |
| `kern/vm.c` | l'horloge à deux aiguilles de `pagination.c` et le compteur de références de `memoire.c`, portés sur les tables de pages (les fichiers d'origine, qui simulent la mémoire, ne sont pas compilés) |

### Écrit pour ce noyau

L'amorçage, les entrées d'interruption, la console, la GDT/IDT, la mémoire virtuelle sur la MMU, le
changement de contexte et le chargeur ELF, les appels système, les pilotes IDE et e1000 (avec leur bout de
PCI), la colle entre les mécanismes, `printf`, la bibliothèque des programmes, le shell, les commandes et
les essais. Aucun code tiers.

## Ce qui n'est pas intégré

- BSD43-Mecanismes : `lfs` (16 fichiers d'un bloc de 64 octets : rien à y brancher ici) ; le passage de
  descripteurs de `prise` et les datagrammes adressés (`so_envoie_a`).
- BSD-KERNEL-DESIGN : `sched`, `access`, `vm`, `fd`, `ffs`, `zfs`, `nfs`, `mbuf`, `ip`, `tcp`, `tcpconn`,
  et le tty de `dev.c` (doublons de ce qui est pris ailleurs, ou sans support ici).
- FUNCTION-POSIX-17 : rien ; FUNCTION-POSIX-24 couvrait le besoin. De ce dernier, seules les quelques
  fonctions listées plus haut : le reste vise les appels système de Linux.

## Limites

- Un processeur ; le noyau n'est pas préemptible ; disque en attente active.
- Pas de gestionnaires de signaux, pas de reprise des tâches (`fg`, `bg`), pas de droits ni d'utilisateurs.
- ffs : écrire réécrit le fichier entier, 256 Kio au plus ; pas de liens ni de renommage ; un disque plein
  pendant la mise à jour d'un répertoire perd son contenu ; rien n'est écrit sur disque avant `sync`,
  `arret` ou l'éviction d'un tampon ; pas de réparation après un arrêt brutal.
- 31 processus, 16 descripteurs par processus, 16 sockets locales, 16 tubes.
- Réseau : adresses fixes, pas de DNS, pas de `listen` pour les programmes ; la pile n'est pas faite pour un
  réseau hostile (voir PILE-TCPIP).

## Essais

`make test` : essais internes (mémoire, horloge), essais depuis le mode utilisateur, shell par la console,
relecture du disque après redémarrage, réseau face à l'hôte, puis les essais utilisateur avec 40 pages en
mémoire. Les appels de `linux/` et `xnu/` sont essayés par
la commande `compat`. Le 29 décembre 2026 : 80/80 (avec `make test CC=gcc LD=ld OBJCOPY=objcopy` sous Linux).

## Essai avec les suites de Leo-76/Linux-Systems

Ces suites (VSX-PCTS, VSTHlite, TET, LSB/FHS) ont leurs propres licences ; aucun de leurs fichiers n'est ici.

**Aucune ne peut être exécutée sur ce noyau, et aucune n'a été lancée.** Leurs tests FHS sont des scripts
`sh` avec fonctions, variables et `test`, que notre shell ne sait pas interpréter. Les tests VSX et VSTHlite
sont des programmes C qui demandent le harnais TET, `stdio`, `setjmp`, des gestionnaires de signaux et bien
plus d'appels système que ceux d'ici.

Ce qui a été fait le 29 décembre 2026 : relever dans les scripts FHS 2.3 bêta les noms attendus, puis regarder
avec `ls` dans le système démarré lesquels existent. Ce n'est pas un passage de la suite, seulement une
présence de noms :

- répertoires de `/` : 4 sur 13 (`bin dev etc tmp`) ; manquent `boot lib media mnt opt sbin srv usr var` ;
- commandes citées pour `/bin` (facultatives comprises) : 10 sur 44 (`cat echo kill ls mkdir ping ps rm sh
  sync`).
