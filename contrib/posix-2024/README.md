# V-24

Implémentations en C des fonctions de POSIX.1-2024 (Issue 8), pour Linux x86-64.
Chaque fonction est préfixée par `px_`, ce qui permet de la comparer à celle de la libc du système.

**Couverture : 1190 des 1244 pages de fonctions de la norme.** Ce qui manque est détaillé plus bas.

## Utilisation

```sh
make          # construit libpx.a
make test     # compile et lance les 16 programmes de test
make clean
```

```c
#include "px_string.h"
/* puis : cc -D_GNU_SOURCE -Iinclude programme.c libpx.a -lm -pthread */
```

Compilateur : GCC (assembleur en ligne et extensions GNU). Le test de `crypt`
compare aussi avec la commande `openssl` quand elle est disponible.

## Contenu

Le code est dans `src/`, les en-têtes publics dans `include/px_*.h`.

| Domaine | En-têtes de la norme couverts |
|---|---|
| Base | `ctype` `string` `strings` `stdlib` `inttypes` `libgen` `search` `assert` `endian` `setjmp` `stdatomic` |
| Caractères et locale | `wctype` `wchar` `uchar` `locale` `langinfo` `iconv` `monetary` `nl_types` `libintl` |
| Entrées/sorties | `stdio` (octets et larges) `unistd` `fcntl` `sys/stat` `sys/statvfs` `sys/uio` `sys/select` `poll` `aio` `devctl` `dirent` `ftw` `glob` `fnmatch` `regex` `wordexp` `ndbm` `fmtmsg` `syslog` `termios` `utmpx` `pwd` `grp` |
| Processus et système | `spawn` `signal` `sched` `sys/wait` `sys/resource` `sys/times` `sys/utsname` `sys/mman` |
| Communication | `sys/socket` `arpa/inet` `netdb` `netinet/in` `net/if` `mqueue` `sys/ipc` `sys/msg` `sys/sem` `sys/shm` |
| Threads | `pthread` (synchronisation et données privées) `semaphore` `threads` |
| Temps et calcul | `time` (avec fuseaux horaires) `math` `complex` `fenv` |

## Ce qui manque

- **Gestion des threads POSIX** (35 fonctions) : `pthread_create`, `join`, `detach`, `exit`,
  `cancel`, `self`, `equal`, `kill`, les attributs `pthread_attr_*`, l'ordonnancement et les
  fonctions de nettoyage. Les écrire demanderait de remplacer le démarrage et le TLS de la libc.
- **`dlfcn.h`** (`dlopen`, `dlsym`…) : il faudrait un éditeur de liens dynamique.
- **Mémoire typée** (`posix_typed_mem_*`, `posix_mem_offset`) : le noyau Linux ne l'offre pas.
- **Fournis par le compilateur ou partagés avec la libc** : `va_start` et consorts, `errno`,
  `environ`, `optarg`, `optind`, `opterr`, `optopt`.

## Limites

### Générales
- Locale C/POSIX uniquement : les variantes `_l` ignorent leur argument, les caractères
  font un octet, `gettext` rend la chaîne d'origine.
- Certaines fonctions s'appuient sur la libc pour des services hors de leur en-tête
  (`malloc`, `stdio`, `towlower`…).
- Les appels système ne sont pas des points d'annulation de threads.
- Les objets `px_` (`px_DIR`, `px_FILE`, `px_regex_t`, mutex, sémaphores…) ne s'utilisent
  qu'avec les fonctions `px_`.

### Bibliothèque standard et E/S
- `qsort` est un tri par tas, non stable.
- `px_free` et `px_realloc` n'acceptent que la mémoire des fonctions d'allocation `px_` ;
  `px_strdup`, `px_setenv`, `px_putenv` et `px_realpath` utilisent le `malloc` de la libc.
- Les fonctions de `atexit` ne sont exécutées que par `px_exit`.
- `strtod` et ses variantes arrondissent toujours au plus proche.
- `rand` et `random` ne donnent pas les mêmes suites que glibc ; `drand48`, si.
- `freopen` sans nom de fichier n'est pas géré.
- `strftime` ne gère ni largeur de champ ni drapeau `+`.

### Calcul
- `float` et `double` sont calculés en `long double` x87 puis arrondis. Les tests acceptent
  1 à 2 ulp en `double` ; en `long double`, l'erreur est plus grande, surtout pour `tgammal`
  et `erfcl`.
- Les fonctions de Bessel et `lgamma` ne sont précises qu'en valeur absolue près de leurs zéros.
- `fenv` n'active pas les interruptions sur exception.

### Processus, threads et système
- `px_fork` n'exécute que les gestionnaires de `px_pthread_atfork` ; la libc n'est pas prévenue.
- Les changements d'identité (`setuid`…) et `sched_*` portent sur le thread appelant.
- Pas de mutex robustes ni de protocoles de priorité. `thrd_create` utilise le
  `pthread_create` de la libc.
- `aio` crée un thread par requête ; une requête lancée ne peut pas être annulée.
- `SIGEV_THREAD` n'est pas géré par `timer_create` ni par `mq_notify`.

### Données et réseau
- `pwd` et `grp` lisent seulement `/etc/passwd` et `/etc/group` (pas de NSS).
- Le résolveur DNS est minimal : UDP, sans repli en TCP ni validation DNSSEC.
- `iconv` : ASCII, ISO-8859-1, UTF-8, UTF-16 et UTF-32.
- `catopen` lit le fichier source des messages, pas le format compilé de `gencat`.
- `ndbm` utilise son propre format de fichier, avec un seul écrivain à la fois.
- `crypt` ne connaît que SHA-512 (`$6$`). `setkey` et `encrypt` sont du DES, obsolète :
  ne les utilisez pour rien de sensible.
- `wordexp` confie l'expansion à `/bin/sh`. Avec `WRDE_NOCMD`, il refuse plus de
  constructions que la norme ne l'exige.
- `regex` choisit les sous-expressions par priorité gourmande, ce qui peut différer de la
  règle POSIX dans des cas ambigus.

## Tests

La plupart des programmes comparent les résultats à ceux de la libc. Là où la libc n'a pas
d'équivalent ou s'écarte de la norme, les valeurs attendues sont écrites dans le test.
Un résultat sans échec ne garantit rien au-delà des cas essayés : ces tests
ne sont pas une suite de certification.
