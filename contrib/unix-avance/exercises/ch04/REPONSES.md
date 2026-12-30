# Chapitre 4

**4.1** Avec `stat`, un lien symbolique donne le type de sa cible ; un lien cassé donne une erreur. Programme `ex4_1`.

**4.2** Avec `umask 777`, les fichiers sont créés sans aucune permission (`----------`). Vérification : `umask 777; touch f; ls -l f`.

**4.3** `chmod u-r f; cat f` : refusé, même pour le propriétaire (root passe outre).

**4.4** `creat` sur un fichier existant le tronque mais garde ses permissions ; le `umask` ne s'applique qu'à la création.

**4.5** Un répertoire contient toujours au moins `.` et `..`, donc sa taille n'est pas nulle sur les systèmes classiques (certains systèmes de fichiers annoncent toutefois d'autres valeurs). Un lien symbolique a la longueur de sa cible, qui ne peut pas être vide.

**4.6** Programme `ex4_6`.

**4.7** Le fichier `core` est créé par le noyau avec des droits fixés (0600), sans suivre le `umask` comme le fait un `cp` ou une redirection.

**4.8** `du` parcourt les noms : un fichier supprimé n'en a plus. `df` compte les blocs alloués du système de fichiers, donc le voit.

**4.9** S'il reste d'autres liens sur le fichier, `unlink` diminue le compteur de liens de l'i-node, ce qui change son état (ctime).

**4.10** La version récursive garde un répertoire ouvert par niveau : la profondeur est limitée par le nombre de descripteurs.

**4.11** Programme `ex4_11` (retour par `fchdir`, plus sûr que `chdir("..")`). Comparer son temps avec `ftw` sur la même arborescence : le gain vient des chemins courts à résoudre ; il dépend du cache.

**4.12** `chroot` enferme un service (serveur FTP, construction de paquets) dans une sous-arborescence. Ce n'est pas un bac à sable suffisant contre root.

**4.13** `utimes` impose les deux valeurs : il faut lire l'autre avec `stat` et la redonner, avec une course possible. `utimensat` a `UTIME_OMIT` : programme `ex4_13`.

**4.14** `stat` sur la boîte aux lettres : la date de modification est la dernière arrivée, la date d'accès la dernière lecture (approximative avec `relatime`).

**4.15** `tar` et `cpio` classiques ne gardent que la date de modification. À l'extraction, la date d'accès est celle de la restauration (ou fixée à la date de modification, selon l'outil). Le format pax peut garder `atime` et `ctime`.

**4.16** Pas de limite de profondeur dans le noyau ; `PATH_MAX` limite la longueur d'un chemin passé en une fois. `getcwd` de glibc peut rendre un chemin plus long. Programme `ex4_16`. Le comportement de `tar` et `cpio` sur ces chemins n'a pas été vérifié ici.

**4.17** `unlink("/dev/fd/1")` échoue (on ne supprime pas dans `/proc`), et `creat` ouvre alors le fichier de la sortie standard. Si on ignorait ce nom, on tronquerait ce fichier.
