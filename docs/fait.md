# Ce qui est fait

État au 28 décembre 2026. Construction, essais et limites générales : [README.md](../README.md).

## Le système

- **Processus** : pagination et mémoire isolée par processus, programmes ELF64 en anneau 3,
  `fork`, `execve` (argv, envp, scripts `#!`, set-uid), `posix_spawn` (`spawn.h`, écrit avec `fork`), `_exit`, `waitpid` (`WNOHANG`, `WUNTRACED`),
  orphelins adoptés par init, groupes et sessions, `brk`, `alarm`, `nanosleep`, `times`.
- **Mémoire** : `mmap` (anonyme ou fichier, privé ou partagé, `MAP_FIXED`), `munmap`, `mprotect`, `msync`,
  `mlock`, `shm_open` ; `SIGSEGV` et `SIGBUS`. Les pages sont fournies dès l'appel (pas de pagination à la demande).
- **Fils d'exécution** : `pthread.h` (création, `join`, mutex, variables de condition, verrous lecteurs-rédacteur,
  barrières, données par fil, annulation, `pthread_kill`), écrit sur un appel de création de fil et un `futex`.
- **IPC et asynchrone** : sémaphores anonymes et nommés, files de messages (`mq_notify` compris), `aio` et
  `lio_listio` (un fil de travail par processus).
- **Nombres à virgule** : `float` et `double` (SSE2), `long double` (x87) ; chaque fil a ses registres et son mode
  d'arrondi, repris par `fork`, remis à neuf par `exec` et dans un gestionnaire de signal. `math.h`, `fenv.h`,
  `complex.h`, `tgmath.h`, `float.h`, `%a %e %f %g` et `strtod` (conversions exactes), `difftime`.
  Les fonctions transcendantes sont approchées : l'erreur n'est bornée par aucune preuve.
- **Écran** : la console comprend les principales séquences VT100/ANSI ; taille du terminal (`tcgetwinsize`,
  `SIGWINCH`), `term.h` (terminfo, dans un format compilé propre à ce système) et `curses.h` pour les caractères simples (fenêtres, tampons, couleurs, étiquettes de touches).
- **Prises** : `AF_UNIX` (flots, datagrammes, `SOCK_SEQPACKET`, descripteurs passés par `SCM_RIGHTS`) et
  boucle locale IPv4 (flots et datagrammes), et TCP/UDP par la carte réseau après `ifconfig up` ; `getaddrinfo`, `getnameinfo`, `inet_pton` et
  `inet_ntop`, bases `/etc/hosts`, `services`, `protocols`, `networks`.
- **Compilateur** : `c17`, écrit pour ce système, compile un sous-ensemble du C en code x86_64 et fait lui-même
  l'édition des liens avec la bibliothèque (en-têtes dans `/usr/include`). Il lit les types entiers, pointeurs,
  tableaux, structures (aussi par valeur), unions, énumérations, champs de bits, littéraux composés et larges,
  `va_list` (`va_arg` aussi sur une structure), `_Generic`, `float` et `double` (selon l'ABI System V x86_64,
  avec `printf("%f")`, `<math.h>` et `<float.h>`), le préprocesseur et plusieurs fichiers (`-c`, `-E`, `-o`,
  `-D`, `-U`, `-I`, `-l`). Il ne compile ni `long double`, `_Complex`, `_Atomic`, `_Thread_local`, les tableaux
  de taille variable, les définitions de fonctions à l'ancienne, l'assembleur en ligne ou les extensions GNU ; il
  s'arrête alors avec un message. `_Generic` ne tient pas compte de `const` ni de `volatile`. Il n'optimise pas. Il lit les archives `.a` (`-l`, `-L`) et se compile lui-même.
- **Outils de développement** : `make`, `lex`, `yacc`, `awk`, `m4`, `patch`, `ar`, `nm`, `strip`, `cflow`,
  `ctags`, `cxref`, avec `-l l` et `-l y`. `make` lance ses commandes une par une. `cflow`, `ctags` et `cxref`
  n'exécutent pas le préprocesseur. `lex` et `yacc` produisent du C que `c17` compile. Le programme `essai_devt`
  les essaie.
- **Signaux** : `sigaction` (`sa_mask`, `SA_RESTART`, `SA_NODEFER`, `SA_RESETHAND`, `SA_NOCLDSTOP`,
  `SA_NOCLDWAIT`), `sigprocmask`, `sigpending`, `sigsuspend`, `pause`, `kill` avec contrôle des droits,
  arrêt et reprise, `EINTR`, fautes du processeur traduites en signaux.
- **Fichiers** : arborescence en mémoire, `open`, `read`, `write`, `lseek`, `ftruncate`, `stat`, `fstat`,
  `access`, `link`, `symlink`, `readlink`, `lstat`, `lchown`, `unlink`, `rename`, `mkdir`, `rmdir`, lecture de répertoire, `chdir`, `getcwd`,
  droits, `chmod`, `fchmod`, propriétaires, `umask`, bit collant, `utime`, `dup`, `dup2`, `fcntl`.
- **Liens symboliques** : au plus 8 par résolution (`ELOOP`), en mémoire comme sur `/disque`.
- **Appels relatifs à un répertoire** : `openat`, `fstatat`, `mkdirat`, `mkfifoat`, `unlinkat`, `renameat`, `linkat`,
  `symlinkat`, `readlinkat`, `fchmodat`, `fchownat`, `faccessat`, `utimensat`, `futimens`, `fchdir`, `fdopendir`.
- **Bibliothèque** : `getline`, `fmemopen`, `open_memstream`, `scandir`, `psiginfo`, `locale_t` et fonctions `_l`, `timegm`, `open_wmemstream`, `getlocalename_l`, les `gettext_l` et
  `posix_devctl`.
- **C11 et divers** : `threads.h`, `stdatomic.h` (avec la chaîne croisée ; `c17` ne le compile pas), `uchar.h`,
  `stdalign.h`, `stdnoreturn.h`, `endian.h` ; `iconv` (US-ASCII, ISO-8859-1, UTF-8, UTF-16, UTF-32), `strfmon`
  (locale C), `ndbm.h` (format propre à ce système), `utmpx.h` (les programmes d'ouverture de session n'y
  écrivent pas), `wordexp` (par `/bin/sh`), flux larges (un caractère vaut un octet). `diff` accepte `-b`, `-c`,
  `-C`, `-e`, `-f`, `-r`, `-u`, `-U`. Le programme `essai_plus` essaie ces ajouts.
- **Mutex robustes** : `EOWNERDEAD` quand le propriétaire disparaît, entre fils comme entre processus.
- **Messages traduits** : `libintl.h` et fichiers `.mo`, choisis d'après `LANGUAGE`, `LC_ALL`, `LC_MESSAGES` et `LANG`.
- **Disque** : pilote IDE (mode programmé, disque maître du premier canal) et système de fichiers maison
  monté sur `/disque`, écrit immédiatement. Un disque vierge (premier bloc nul) est formaté ; tout autre
  contenu est laissé intact. 256 fichiers et dossiers, 2 Mo par fichier. Pas de journal : une coupure en
  cours d'écriture peut laisser le système de fichiers incohérent. Sans disque, le démarrage est inchangé.
- **Tubes** : `pipe` et FIFO, écritures atomiques jusqu'à `PIPE_BUF`, `SIGPIPE`, `O_NONBLOCK`.
- **Terminal** : série, écran VGA et clavier PS/2 ; mode canonique ou brut (`termios` réduit),
  Ctrl-C, Ctrl-\\, Ctrl-Z, Ctrl-D, `SIGTTIN`, `SIGTTOU`, `SIGHUP`.
- **IPC System V** : files de messages, ensembles de sémaphores (dont `SEM_UNDO`) et mémoire partagée,
  `ftok`, `ipcs` et `ipcrm`. 32 objets de chaque genre, 64 messages par file, 32 sémaphores par ensemble,
  2 Mo par segment.
- **Pseudo-terminaux** : `posix_openpt`, `grantpt`, `unlockpt`, `ptsname`, `ptsname_r` ; huit terminaux
  `/dev/pts/0` à `7`, avec la même discipline de ligne que la console, terminal de contrôle et raccrochage.
- **Identités et processus** : `setreuid`, `setregid`, `setresuid`, `setresgid`, `getresuid`, `getresgid`,
  `fchown`, `waitid`, `ppoll`, `fexecve` (exécutables ELF ; un script rend `ENOEXEC`).
- **Aléa** : `getentropy` utilise l'instruction `RDRAND` quand le processeur l'a. Sinon (processeur par défaut
  de QEMU), un repli mélange par SHA-256 les instants des entrées clavier et série et des opérations du disque
  (TSC, horloge). Il refuse (`EAGAIN`) avant 64 événements d'entrée. **Il est plus faible qu'un générateur
  matériel, n'estime pas l'entropie réelle et n'est pas audité** ; sous émulateur ou avec une entrée pilotée
  par une machine, ses instants peuvent être prévisibles.
- **Chiffrement** (pédagogique, **non audité**) : SHA-256, SHA-512, HMAC, PBKDF2, ChaCha20-Poly1305 dans
  `crypto/`, `sha256sum`, `sha512sum`, et `chiffre` (`secure/`) pour un fichier.
- **Comptes** : mots de passe salés et dérivés dans `/etc/shadow` (lisible par root seul), `passwd`, `su`,
  `login`. Les comptes sont livrés verrouillés ; `passwd` et `chiffre -c` exigent `getentropy`. La console
  reste un shell root sans mot de passe.
- **Paquets** : `paquet` (`packages/`), sans signature ni dépendances.
- **psh** : un second shell, avec historique et complétion ; sans contrôle des travaux, ni `trap`, ni `alias`.
- **pdp11** : émulateur du processeur PDP-11 qui exécute des programmes d'UNIX V7 (`pdp11 racine programme`).
  Les programmes de la V7 ne sont **pas** fournis : sans eux il ne sert qu'à vos propres programmes PDP-11.
- **Trace** : `trace commande` écrit les appels système de la commande et de ses fils ; une exécution set-uid
  l'arrête.
- **Utilisateur** : mini libc, init, shell écrit de zéro (tubes, redirections, structures, fonctions, `$(...)`,
  `jobs` `fg` `bg`), utilitaires réunis dans `boite`.

Essayé aussi dans Parallels (Intel, BIOS, sans port série) : démarrage et 59/59 essais.

## Ajouts récents

- Noyau : verrous d'enregistrement `fcntl` (avec `EDEADLK`), groupes supplémentaires, groupes de
  processus orphelins, `termios` (`VMIN`/`VTIME`, `tcflush`, `tcflow`, modes d'entrée).
- Libc : `FILE *` et `scanf`, `setjmp`/`sigsetjmp`, temps (`gmtime`, `mktime`, `strftime`, `TZ` sans heure
  d'été), `/etc/passwd` et `/etc/group`, `sysconf`/`pathconf`, `qsort`, `strtok`, `system`, locale `C`.

## Droits, terminaux et réseau : derniers ajouts

- **Droits** : un fichier modifié (écriture ou troncature) par un autre que root perd ses bits set-uid et set-gid ;
  `chmod` ne donne pas le set-gid à qui n'est pas du groupe du fichier ; un répertoire set-gid transmet son groupe et ce
  bit à ses sous-répertoires.
- **Groupes** : `getgrouplist` et `initgroups` ; `su` et `login` posent les groupes supplémentaires de `/etc/group`.
- **Terminaux** : `getty` ouvre un terminal, demande un nom et lance `login`. `init` ne le lance pas.
- **`at` et `crontab`** : `/etc/at.allow`, `at.deny`, `cron.allow`, `cron.deny` sont lus (les `.deny` livrés sont vides).
- **Noms** : `getaddrinfo` et `getnameinfo` interrogent, après `/etc/hosts`, le serveur `nameserver` de
  `/etc/resolv.conf` (A et PTR par UDP, IPv4 ; aucun serveur par défaut ; ni cache, ni TCP, ni liste de domaines).
  Commande `host`.
- **Réseau** : `netstat` (prises, interfaces, routes), `eth0` dans `if_nameindex` quand la carte est allumée, diffusion
  UDP seulement avec `SO_BROADCAST`.

## Manuel, réglages et outils

- Commande `man` et une page de manuel par commande (`share/man/man1/`).
- Fuseaux horaires, locales et claviers écrits pour ce projet ; commandes `tzsel`, `ldate`, `kbdmap`.
- Outils de développement dans `tools/` : lancer des commandes sous QEMU, vérifier le dépôt,
  retrouver une fonction d'après une adresse, mesurer les tailles.

## Bibliothèques

- `libcodec`, `libjson`, `libini`, `libreseau`, `libson` ; commandes `base64`, `json`, `ping`, `bip`.
- `libutil`, `libsbuf`, `libmd`, `libexecinfo` (adresses sans noms de fonctions) et `<sys/tree.h>`.
- `libv7` : `crypt` (DES, faible, gardé pour l'histoire), entiers de taille quelconque, `dbm`, traces
  et quelques fonctions de l'époque d'UNIX V7.

## Matériel

- Pilotes PCI, clavier chargeable, disque SATA (AHCI), son AC97, cartes réseau e1000 et Realtek
  RTL8111/8168 (celle-ci sans essai automatique : QEMU ne l'émule pas).
- Clavier et souris USB (xHCI), démarrage UEFI avec affichage graphique.

## Commandes à la manière de la V7

`banner`, `rev`, `col`, `cb`, `look`, `lorder`, `ptx`, `deroff`, `roff`, `nroff`, `factor`, `primes`, `sum`,
`size`, `units`, `dc`, `wall`, `write`, `who`, `mail`, `quot`, `calendar`, `cc`, `egrep`, `fgrep`, `tar`,
`crypt`, `diff3`, `graph`, `plot`, `spline`, `typo`, `bas`.

## Jeux

`arithmetic`, `moo`, `hangman`, `anagram`, `bj`, `quiz`, `fortune`, `maze`, `bcd`, `ppt`, `fish`, `ttt`,
`cubic`, `reversi`, `checkers`, `backgammon`, `chess`, et `grotte`, un jeu de caverne original.

## Assembleur et éditeur de liens

`as` (x86_64, syntaxe AT&T, sous-ensemble) et `ld` (ELF64 statique, archives). `ld` lie les objets de `as` et de
`c17 -c`. `c17` n'a pas été modifié et garde son propre éditeur de liens.

## Disques

`/dev/disque` donne le disque IDE brut (écriture refusée tant qu'il est monté) ; appels `mount` et `umount` pour
`/disque`. `mkfs`, `mount`, `umount`, `mknod`, `icheck`, `dcheck`, `ncheck`, `clri`, et `dump`/`restor` par niveaux
(les suppressions de fichiers ne sont pas enregistrées).

## Comptabilité

Appel `acct` : un enregistrement par processus terminé. `accton`, `sa`, `ac`, `last`, et `pstat`, `iostat` pour
l'état du noyau. `ac` et `last` ne voient que les sessions finies pendant que la comptabilité est allumée.

## Mise au point

Appel `ptrace` (pour `adb`) et relevé de profil à chaque tic (pour `prof`). `ld` écrit désormais la table des
symboles. `adb` n'a pas de désassembleur. `lint` lit les mots du source : ni préprocesseur ni vérification des types.

## Documents

`spell` (dictionnaire français de quelques milliers de mots, sans accents, dans `share/dict/`), `tbl`, `eqn`,
`troff` (PostScript en Courier, sans macros) et `refer`. Ce sont des sous-ensembles écrits ici.

## Liaisons et leçons

`/dev/tty01` (second port série) et `cu`. `uucp` copie un fichier entre deux machines par TCP, vers le dossier
public que sert `uucpd` : ce n'est pas le protocole UUCP, et il n'y a ni authentification ni chiffrement.
`learn` a des leçons écrites ici sur les fichiers et les tubes (`share/learn/`).

## Fortran

`f77` traduit un sous-ensemble de Fortran 77 en assembleur, assemblé par `as` et lié par `ld` ; `ratfor` produit
ce Fortran. Les entiers sont sur 64 bits, `REAL` est en double précision, les blancs séparent les mots. Pas de
`COMPLEX`, de fichiers, de sous-chaînes ni de `//`.

## Réseau (`sys/netinet/`)

ARP, IPv4, ICMP (réponse au ping), UDP et TCP, avec les commandes `ifconfig` et `nc`.
Au démarrage, `dhclient` demande une adresse (DHCP) ; sans réponse, la pile reste éteinte. Le bail n'est
pas renouvelé et le serveur de noms est ignoré. `ifconfig up` prend les réglages du réseau de QEMU.

Limites : une seule carte, pas de fragments, pas de contrôle de congestion, TCP ne garde pas les
segments arrivés dans le désordre, pas de noms de domaine.

## Appels à la manière de BSD (`sys/bsd/`)

`rfork`, `close_range`, `closefrom`, `issetugid` ; `procctl` (faucheur d'orphelins, signal à la mort du père, trace et
nouveaux privilèges interdits) ; `ktrace` et `utrace` ; `_umtx_op` ; `sysctlbyname` ; description des processus
(`kinfo_getproc` et voisines). Commandes `ktrace`, `kdump`, `proccontrol`, `procstat`. Sous-ensembles seulement, sans
compatibilité binaire : limites dans [sys/bsd/README](../sys/bsd/README).

## Ce qui n'est pas fait

- De la V7 : les pilotes PDP-11 (aucune machine pour les essayer).
- Matériel : Wi-Fi, Bluetooth, NVMe, accélération 3D.

## Essayer

```bash
make CROSS= iso
make CROSS= test
python3 tests/shell.py
```

## libexec, rescue, cddl

- `/usr/libexec` : `getty`, `atrun` (travaux `at` échus, sans `cron`), `fingerd` (à lancer à la main), `mail.local`
  (dépôt dans `/var/mail`, root seulement). `save-entropy` n'est pas fait : pas de `/dev/random` à réalimenter.
- `/rescue` : `sh`, les utilitaires de `boite` et les commandes de disques en un seul programme.
- `dtrace` : appels système par programme et par appel, à partir de `ktrace` ; ni langage D ni sondes du noyau.
  Pas de ZFS.
