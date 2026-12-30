# contrib

Du code qui a sa propre construction et que V1 ne compile pas.
Exception : `micropython/`, repris de MicroPython (MIT), que la construction compile pour la commande `python`.

- `posix-2017/` : des fonctions et des utilitaires de POSIX.1-2017 pour Linux x86-64, du même auteur
  que V1, avec leurs essais (voir son README).
- `posix-2024/` : des fonctions de POSIX.1-2024 pour Linux x86-64, préfixées `px_`, du même auteur
  que V1, sous la licence MIT de V1. Elles s'appuient sur le noyau Linux et la glibc : la construction de V1
  ne les compile pas et le noyau ne les utilise pas. Voir leur README.
- `noyau-freebsd/` : des modèles en espace utilisateur de mécanismes d'un noyau de type FreeBSD,
  du même auteur que V1, avec leurs essais (`make check`). La construction de V1 ne les compile pas
  et le noyau ne les utilise pas. Voir leur README.
- `reseau-tcpip/` : une pile TCP/IP (ARP, IPv4, ICMP, UDP, TCP) en programme ordinaire, du même auteur
  que V1. `make test` passe aussi sur macOS ; le programme `pile` demande les en-têtes de Linux. La
  construction de V1 ne la compile pas et le noyau ne l'utilise pas. Voir son README.
- `noyau-bsd43/` : des mécanismes dans l'esprit de 4.3BSD et 4.4BSD, en programmes ordinaires, du même
  auteur que V1, avec leurs essais (`make`). La construction de V1 ne les compile pas.
- `unix-avance/` : les programmes et exercices d'*Advanced Programming in the UNIX Environment* (3e édition)
  réécrits par le même auteur que V1, pour Linux ; le livre n'est ni copié ni inclus. La construction de V1
  ne les compile pas. Voir leur README.
