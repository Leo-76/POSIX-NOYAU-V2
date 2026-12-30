# Chapitre 10

**10.1** Sans la boucle, `pause` n'est exécutée qu'une fois : au premier signal, le gestionnaire retourne, `main` se termine et le processus s'arrête.

**10.2** Programme `ex10_2`.

**10.3** De bas en haut : `main` → `sleep2` → `pause`, puis le gestionnaire `SIGINT`, puis par-dessus le gestionnaire `SIGALRM`. Le `longjmp` de ce dernier dépile les deux gestionnaires jusqu'à `sleep2`.

**10.4** L'alarme est armée avant `setjmp` : si elle arrive entre les deux, `longjmp` utilise un tampon non initialisé. Appeler `setjmp` d'abord, puis `alarm`.

**10.5** Programme `ex10_5`.

**10.6** Programme `ex10_6`.

**10.7** Pour que le parent voie une terminaison par `SIGABRT` (état de sortie, fichier core), ce que `_exit` ne donnerait pas.

**10.8** L'UID réel dit qui a envoyé le signal ; l'UID effectif d'un programme set-user-ID désignerait le propriétaire du programme.

**10.9** Programme `ex10_9`.

**10.10** `sleep` garantit au moins la durée demandée ; les retards s'accumulent et `tm_sec` dérive. Un démon à heure fixe calcule la prochaine échéance et dort jusqu'à elle (`clock_nanosleep` absolu, option `-a` de `ex10_10`). La mesure sur une nuit n'a pas été faite.

**10.11** La première écriture qui dépasse la limite est partielle (elle s'arrête à 1024), la suivante lève `SIGXFSZ` et échoue avec `EFBIG`. Programme `ex10_11` ; observé sous Linux seulement.

**10.12** `fwrite` termine : la bibliothèque reprend les écritures partielles et le gestionnaire est installé avec `SA_RESTART`. Sur un fichier ordinaire, le signal peut n'être traité qu'à la fin d'un `write`. Programme `ex10_12 [MiO [fichier]]`.
