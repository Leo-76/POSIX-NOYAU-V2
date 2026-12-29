# linux/ : appels nommés comme ceux de Linux

Réécriture, fichier par fichier, de `sys/gnu/linux/` pour le noyau d'essai. Aucun code de Linux n'est
repris, et aucun programme Linux ne tourne : numéros et structures sont ceux de `include/compat.h`.

| Fichier | Contenu | Écart avec `sys/gnu/linux/` |
|---|---|---|
| `aiguillage.c` | aiguillage, avis du noyau (fermeture, création, suppression) | les avis étaient dans le système de fichiers |
| `attente.c` | epoll (niveau, EPOLLONESHOT) | tubes, sockets locales, terminal et descripteurs de `evenements.c` seulement |
| `evenements.c` | eventfd, timerfd, signalfd, inotify | durées en tics ; signalfd ne donne que le numéro ; ajoute `SYS_masque` |
| `fichiers.c` | flock, copy_file_range | pas de limite de taille par processus |
| `memoire.c` | memfd_create, mincore, mremap, madvise | ajoute mmap et munmap anonymes, que le noyau n'avait pas ; memfd ne se projette pas |
| `processus.c` | prctl | |
| `reseau_linux.c` | sendmmsg, recvmmsg | il n'y a pas de sendmsg : un message est une zone (`struct msg_multi`) |
| `systeme.c` | sysinfo | |
| `xattr.c` | attributs « user. » (`/tmp`, `/dev`, memfd) | 32 attributs de 256 octets ; pas de droits |

Les erreurs sont rendues en négatif (`-EINVAL`…), mais `read` et `write` sur ces descripteurs rendent -1
comme partout dans ce noyau, sauf `-EAGAIN` en mode non bloquant.
