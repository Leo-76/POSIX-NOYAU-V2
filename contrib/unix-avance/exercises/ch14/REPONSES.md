# Chapitre 14

**14.1** Sous Linux, un nouveau lecteur obtient le verrou même si un écrivain attend : l'écrivain peut mourir de faim. Programme `ex14_1`.

**14.2** `fd_set` est un tableau de `long` utilisé comme champ de bits ; `FD_ZERO`, `FD_SET`, `FD_CLR`, `FD_ISSET` calculent l'indice `fd / 64` et le masque `1 << (fd % 64)`. `select` passe le tableau au noyau, qui le modifie.

**14.3** La glibc ignore un `FD_SETSIZE` redéfini. On alloue soi-même le tableau (programme `ex14_3`), ou mieux, on utilise `poll` ou `epoll`.

**14.4** Même idée (ensembles en bits) et mêmes opérations. `sigset_t` a des fonctions qui renvoient des erreurs et un type de 1024 bits dans glibc ; `fd_set` n'a que des macros sans vérification des bornes.

**14.5** Programme `ex14_5`. `poll` est limité à la milliseconde.

**14.6** Oui, avec les verrous attachés à la description de fichier (OFD, Linux). Les verrous POSIX classiques conviennent mal : ils ne sont pas hérités. Programme `ex14_6`.

**14.7** Programme `ex14_7` : la capacité (65536 par défaut) dépasse `PIPE_BUF` (4096), qui ne concerne que l'atomicité.

**14.8** Programme `ex14_8` : une seule requête à la fois pour garder l'ordre sur tubes et terminaux, et positions suivies à la main pour les fichiers.

**14.9** Programme `ex14_9` ; le seuil dépend de la machine et `/dev/null` ne mesure que le coût des appels.

**14.10** La date d'accès peut être mise à jour à la lecture des pages, mais `relatime` l'évite le plus souvent. Programme `ex14_11`.

**14.11** La projection reste valide après `close`. Programme `ex14_11`.
