# BSD-KERNEL-DESIGN

Implémentations originales en C11 de mécanismes de noyau de type FreeBSD, chapitre par chapitre.
Ce sont des **modèles en espace utilisateur** : ni un noyau amorçable, ni du code FreeBSD.
Aucun texte du livre qui a servi de plan n'est inclus.

`make check` compile avec `-Werror`, ASan et UBSan, puis lance les tests.

| Ch. | Module | Contenu | Principales simplifications |
|----|--------|---------|-----------------------------|
| 3 | callout | roue temporelle | un seul CPU |
| 4 | sched | files de priorité, score d'interactivité, héritage de priorité | pas de préemption ni SMP |
| 5 | access | ACL POSIX.1e, étiquettes MAC, droits de capacité | pas de jails, audit, chiffrement |
| 6 | buddy, vm | allocateur buddy, copie sur écriture, horloge, swap | pas de slab/UMA ni de vrai MMU |
| 7 | fd | descripteurs, tubes | pas de VFS |
| 8 | dev | discipline de ligne tty, C-LOOK | pas de pilotes ni GEOM |
| 9 | ffs | groupes de cylindres, indirection double, liens, renommage, troncature, fsck, images | pas de soft updates, journal ni permissions |
| 10 | zfs | copie sur écriture, sommes de contrôle, instantanés | pas de RAID-Z ni ZIL |
| 11 | nfs | cache de requêtes dupliquées, baux | pas de protocole réseau |
| 12 | mbuf | chaînes de tampons | pas de sockets |
| 13 | ip | somme de contrôle, réassemblage, routage par préfixe | IPv4 seulement |
| 14 | tcp, tcpconn | états, NewReno, RTT ; vrais segments, fenêtre glissante, réassemblage, retransmission, RST | pas d'options, SACK, ouverture simultanée, UDP, SCTP |
| 15 | boot | initialisation ordonnée (SYSINIT) | pas de chargeur |

Les chapitres 1 et 2 (histoire et vue d'ensemble) n'ont pas de module.
