# Chapitre 17

**17.1** Un tube ne garde pas les limites des messages : préfixer chaque message de sa longueur, écrire en une fois au plus `PIPE_BUF` octets, ou un tube par file. Pour éviter les copies, les threads liraient la file eux-mêmes, ou on utiliserait des files POSIX avec `mq_notify`.

**17.2** Programme `ex17_2`.

**17.3** Une déclaration (`extern`) annonce le nom ; la définition réserve la mémoire, une seule fois dans le programme.

**17.4** Programme `ex17_4`.

**17.5** Tenir à jour le `fd_set` et le tableau de `pollfd` au lieu de les reconstruire, et arrêter le parcours quand tous les descripteurs prêts sont traités. Fait dans `server/opend2.c`.

**17.6** Il y a une course entre le `stat` et le `unlink`, et `stat` suit les liens symboliques (il faudrait `lstat`) : le fichier vérifié n'est pas forcément celui qu'on supprime.

**17.7** Un message de contrôle contenant un tableau, ou plusieurs messages `SCM_RIGHTS`. Sous Linux les deux passent (le noyau regroupe). Programme `ex17_7`.
