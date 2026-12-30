# Chapitre 19

**19.1** Le serveur (`telnetd`, `rlogind`) tourne en root : il ajuste propriétaire et droits de l'esclave avant ou pendant `login`. Sur les systèmes actuels, `devpts` et `grantpt` le font.

**19.2** Programme `ex19_2`.

**19.3** Une boucle `poll` sur l'entrée et le maître, dans un seul processus : c'est la forme de `pty/script.c`.

**19.4** Oui : rouvrir l'esclave par son nom en `O_RDONLY` et `O_WRONLY` puis `dup2`. Programme `ex19_4`.

**19.5** Le shell de connexion est chef de la session du terminal réel, son groupe est en arrière-plan pendant que `pty cat` (le groupe de `pty`, parent et enfant) est au premier plan. `cat` est chef d'une nouvelle session sur l'esclave, seul groupe au premier plan de ce pseudo-terminal.

**19.6** Ctrl-D est lu par le `pty` parent, écrit sur le maître, et la discipline de ligne de l'esclave donne une fin de fichier à `cat`, qui se termine. La lecture du maître échoue alors chez le `pty` enfant, qui sort de sa boucle et prévient (ou arrête) le `pty` qui lit le clavier. Non vérifié avec la comptabilité des processus.

**19.7** `pty/script.c` ajoute une ligne datée au début et à la fin.

**19.8** `data` est lu par `pty` et écrit sur le maître ; la discipline de ligne de l'esclave renvoie l'écho, que `pty` recopie sur la sortie, même si `ttyname` ne lit jamais. 

**19.9** Programme `ex19_9`. Fermer le maître envoie `SIGHUP` au groupe au premier plan de l'esclave : l'esclave se termine par ce signal. Sous Linux, `TIOCSIG` refuse `SIGTERM` (seulement `SIGINT`, `SIGQUIT`, `SIGTSTP`) : on lit le groupe au premier plan avec `tcgetpgrp` sur le maître et on lui envoie le signal avec `kill`.
