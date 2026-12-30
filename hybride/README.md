# hybride/ : NOYAU-BSD

Noyau x86_64 pour QEMU, bâti sur les mécanismes de nos dépôts « à la BSD », avec ce qu'il fallait écrire
pour qu'ils tournent sur la machine. C'est un noyau expérimental, à un seul processeur, sans prétention de
compatibilité avec BSD, POSIX ou Linux.

Ce noyau est séparé de celui de V1 : la construction de V1 ne le compile pas, et il n'en partage aucun code
compilé. Malgré le nom du dossier, ce n'est pas un noyau hybride au sens Mach + BSD.

```bash
make            # build/noyau.elf
make test       # démarre QEMU plusieurs fois et vérifie (port série, disque, réseau)
make lancer     # console dans le terminal (commande arret, ou Ctrl-A puis X)
```

Il faut `x86_64-elf-gcc`, `qemu-system-x86_64` et Python 3. `make lancer` ouvre les ports locaux 8007 (écho)
et 8080 (HTTP).

## Rangement

Comme à la racine du dépôt (`bsd/`, `gnu/`, `xnu/`), un dossier par usage :

```
bin/          sh, boite (cat, ls, echo, ...)
sbin/         init
lib/          libu (programmes), libpx (chaînes), libformat (printf, aussi utilisé par le noyau)
include/      en-têtes
sys/kern/     le noyau
sys/bsd43/    mécanismes de BSD43-Mecanismes
sys/design/   mécanismes de BSD-KERNEL-DESIGN
sys/netinet/  pile réseau
tests/        essais
```

## Ce qu'il fait

- Amorçage Multiboot 1, mode 64 bits, console série, interruptions (8259), horloge à 100 Hz.
- Pages physiques (buddy), tas du noyau, pagination à la demande, copie à l'écriture, échange sur disque.
- Processus en mode utilisateur, chargement d'ELF, `fork`, `exec`, `wait`, signaux (action par défaut ou
  ignorés), ordonnanceur préemptif pour le mode utilisateur, appels système par `int 0x80`.
- Fichiers ffs sur disque IDE (conservés d'un démarrage à l'autre), `/tmp` et `/dev` en mémoire, tubes,
  sockets locales.
- Terminal (édition de ligne, ^C, ^D) et shell (`|`, `<`, `>`, `>>`, `;`, `&`, `cd`, `exit`).
- Commandes : cat ls echo mkdir rm wc ps kill sleep sync arret etat ping http.
- Réseau : carte e1000, ARP, IPv4, ICMP, UDP, TCP ; écho (port 7), HTTP (port 80, `/www/index.html`),
  client TCP, ping. Adresse fixe 10.0.2.15 (réseau « user » de QEMU).

## D'où vient le code

### Repris tel quel

| Origine | Fichiers |
|---|---|
| BSD43-Mecanismes | `sys/bsd43/` : processus, terminal, mbuf (tubes), prise (sockets locales), route |
| BSD-KERNEL-DESIGN | `sys/design/` : callout (minuteries), boot (ordre d'initialisation), buddy.c |
| PILE-TCPIP | `sys/netinet/` : arp, icmp, tcp, udp |
| FUNCTION-POSIX-24 | `lib/libpx/` : fonctions de chaînes, ctype, strtol, qsort, bsearch (préfixe `px_` retiré à la compilation) |

### Adapté (les ajouts sont marqués « NOYAU-BSD » ou décrits en tête de fichier)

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
| `sys/kern/net.c` | services d'écho et HTTP d'après `PILE-TCPIP/app/pile.c` |
| `sys/kern/vm.c` | l'horloge à deux aiguilles de `pagination.c` et le compteur de références de `memoire.c`, portés sur les tables de pages (les fichiers d'origine, qui simulent la mémoire, ne sont pas compilés) |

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
  garde l'ancien contenu (mais un ajout est alors refusé même si l'ancien et le nouveau tiendraient
  l'un après l'autre) ; rien n'est écrit sur disque avant `sync`,
  `arret` ou l'éviction d'un tampon ; pas de réparation après un arrêt brutal.
- 31 processus, 16 descripteurs par processus, 16 sockets locales, 16 tubes.
- Réseau : adresses fixes, pas de DNS, pas de `listen` pour les programmes ; la pile n'est pas faite pour un
  réseau hostile (voir PILE-TCPIP).

## Essais

`make test` : essais internes (mémoire, horloge), essais depuis le mode utilisateur, shell par la console,
relecture du disque après redémarrage, réseau face à l'hôte, puis les essais utilisateur avec 40 pages en
mémoire. Le 29 décembre 2026 : 53/53.

Puis `tests/limites.py` : disque plein, table des processus pleine, lignes et tubes démesurés, coupure
brutale après `sync`, connexions en nombre. 21/21.
