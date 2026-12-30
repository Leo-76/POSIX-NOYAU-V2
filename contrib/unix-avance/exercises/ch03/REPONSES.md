# Chapitre 3

**3.1** `read` et `write` ne sont pas tamponnées dans le processus, mais le noyau garde les données dans son cache de pages (sauf `O_DIRECT` ou périphérique brut). « Sans tampon » veut dire : un appel système par appel.

**3.2** Programme `ex3_2`.

**3.3** `fd1` et `fd2` désignent la même entrée de la table des fichiers ouverts, `fd3` une autre ; les deux entrées désignent le même i-node. `F_SETFD` sur `fd1` ne touche que `fd1` (drapeau du descripteur). `F_SETFL` touche `fd1` et `fd2` (drapeaux de l'entrée partagée), pas `fd3`.

**3.4** Si `fd` vaut 1 : `dup2(1,0)` fait pointer 0 sur le fichier, `dup2(1,1)` ne fait rien, `dup2(1,2)` fait pointer 2 dessus ; fermer 1 perdrait la sortie standard. Si `fd` vaut 3 : les trois `dup2` créent trois références de plus, et fermer 3 est nécessaire.

**3.5** `> outfile 2>&1` : la sortie va dans le fichier, puis l'erreur copie la sortie : les deux dans le fichier. `2>&1 > outfile` : l'erreur copie d'abord la sortie actuelle (le terminal), puis seule la sortie est redirigée.

**3.6** On peut lire n'importe où après `lseek`, mais on ne peut pas remplacer des données : chaque écriture va à la fin. Programme `ex3_6`. (`pwrite` sous Linux ajoute aussi à la fin, contrairement à POSIX.)
