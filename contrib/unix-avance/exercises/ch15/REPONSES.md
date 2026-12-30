# Chapitre 15

**15.1** Sans le `close` final, le pager ne reçoit jamais la fin de fichier : il attend, et le parent attend le pager. Interblocage.

**15.2** Le parent peut se terminer avant le pager : le shell reprend la main pendant que le pager lit encore le terminal.

**15.3** `popen` réussit (c'est le shell qui est lancé) ; la sortie est vide et `pclose` rend le statut 127. Programme `ex15_3`.

**15.4** Le shell affiche un statut 141 (128 + `SIGPIPE`), ou `echo $?` après la commande.

**15.5** Programme `ex15_5` : écrire et lire avec des flux, en mettant le flux d'écriture en tampon par ligne.

**15.6** `system` utiliserait `wait` et pourrait récolter l'enfant de `popen` ; `pclose` échouerait ensuite faute d'enfant.

**15.7** Écrivain fermé : `select` annonce lisible (la lecture rend 0) ; `poll` sous Linux rend `POLLHUP`, avec `POLLIN` s'il reste des données. Lecteur fermé : `select` annonce inscriptible ; `poll` rend `POLLERR`. Programme `ex15_7`.

**15.8** Elle écrit sur l'erreur standard du père : `popen` ne redirige que la sortie (ajouter `2>&1` pour la capturer).

**15.9** Le shell transmet le statut de la dernière commande en se terminant ; `pclose` l'attend. Avec une commande unique, beaucoup de shells se remplacent par elle (`exec`).

**15.10** Ouvrir en lecture avec `O_NONBLOCK`, puis en écriture, puis retirer `O_NONBLOCK`. Programme `ex15_10`.

**15.11** Il retire le message : le destinataire ne l'aura pas. Il lui suffit de connaître l'identifiant de la file (visible avec `ipcs`) et d'avoir le droit de lecture ; pas besoin de la clé.

**15.12** Les identifiants sont recalculés avec un numéro de séquence : ils augmentent même après suppression. Les files `IPC_PRIVATE` restent visibles dans `ipcs` tant qu'on ne les supprime pas. Programme `ex15_12` (`KEEP_QUEUES=1` pour les conserver).

**15.13** Stocker des décalages depuis le début du segment, pas des adresses : chaque processus peut attacher le segment ailleurs.

**15.14** Enfant d'abord : il attend (`WAIT_PARENT`). Le parent, `i = 0`, lit 0, écrit 1, prévient. L'enfant, `i = 1`, lit 1, écrit 2, prévient. Puis parent `i = 2`, lit 2 ; enfant `i = 3`, lit 3 ; et ainsi de suite : `update` rend toujours `i`.

**15.15 à 15.18** Programme `ex15_15` : mémoire XSI, alternance par sémaphores XSI (sans argument), verrous d'enregistrement (`lock`) ou sémaphores POSIX (`posix`).
