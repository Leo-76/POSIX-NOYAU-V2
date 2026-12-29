# osfmk/linux/ : appels nommés comme ceux de Linux

Réécriture de `sys/gnu/linux/` de V1 pour ce noyau, à la place que tient la traduction Linux dans
`XNU-hybride-lx-sources`. Aucun code de Linux n'est repris, et aucun programme Linux ne tourne : numéros et
structures sont ceux de `include/compat.h`.

| Fichier | Contenu | Remarque |
|---|---|---|
| `aiguillage.c` | aiguillage, avis du noyau (fermeture, création, suppression) | |
| `sys.c` | prctl, sysinfo | |
| `eventpoll.c` | epoll (niveau, EPOLLONESHOT) | tubes, sockets locales, terminal et descripteurs ci-dessous seulement |
| `anon_inodes.c` | ce que les descripteurs sans fichier ont en commun | |
| `eventfd.c`, `timerfd.c`, `signalfd.c` | | durées en tics ; signalfd ne donne que le numéro ; ajoute `SYS_masque` |
| `inotify.c` | inotify | |
| `locks.c`, `read_write.c` | flock, copy_file_range | pas de limite de taille par processus |
| `xattr.c` | attributs « user. » (`/tmp`, `/dev`, memfd) | 32 attributs de 256 octets ; pas de droits |
| `memfd.c`, `mmap.c`, `mincore.c`, `mremap.c`, `madvise.c` | memfd_create, mmap, munmap, mincore, mremap, madvise | mmap anonyme seulement ; memfd ne se projette pas |
| `socket.c` | sendmmsg, recvmmsg | pas de sendmsg : un message est une zone (`struct msg_multi`) |
| `random.c` | getrandom | **pas sûr pour des clés** : aucune réserve d'entropie |

Les erreurs sont rendues en négatif (`-EINVAL`…), mais `read` et `write` sur ces descripteurs rendent -1
comme partout dans ce noyau, sauf `-EAGAIN` en mode non bloquant.
