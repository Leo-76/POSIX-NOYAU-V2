# Exemples de programmes C

Des programmes POSIX ordinaires, à compiler dans le système avec `c17`.
Ils sont installés dans `/usr/share/exemples`.

| Fichier | Montre |
|---|---|
| `arguments.c` | `getopt`, `strtol`, codes de retour |
| `fichiers.c` | `open`, `write`, `stdio`, `stat`, `lseek`, `unlink` |
| `processus.c` | `fork`, `waitpid`, `execlp` |
| `tubes.c` | `pipe`, `dup2`, `fdopen`, dialogue avec `sort` |
| `signaux.c` | `sigaction`, `sigsuspend`, `alarm`, `kill` |
| `fils.c` | `pthread_create`, mutex, variables de condition |
| `tri.c` | `qsort`, `bsearch`, `calloc`, crible d'Ératosthène |

Au clavier, après le démarrage :

    cd /tmp
    c17 -o tri /usr/share/exemples/tri.c
    ./tri

`fils.c` se lie avec `-lpthread`, comme ailleurs :

    c17 -o fils /usr/share/exemples/fils.c -lpthread

L'essai `tests/exemples.py` compile et lance chacun d'eux sous QEMU.
