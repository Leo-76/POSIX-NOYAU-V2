# Chapitre 8

**8.1** La glibc actuelle ne ferme pas la sortie dans `exit`. On simule avec `fclose(stdout)` dans l'enfant : programme `ex8_1`.

**8.2** L'enfant, en revenant de la fonction, détruit le cadre de pile que le parent utilise encore : comportement indéfini (souvent une erreur de segmentation). Programme `ex8_2` : ici le processus abîmé continue dans le mauvais code (message `fork: Success`, statut 1).

**8.3** Programme `ex8_3`.

**8.4** La synchronisation ordonne parent et enfant d'un même lancement, mais le shell lance le programme suivant dès que le parent se termine, pendant que l'enfant écrit encore. Faire attendre le parent (`waitpid`) règle le cas ; faire écrire l'enfant d'abord sans que le parent l'attende ne suffirait pas. Programme `ex8_4`.

**8.5** `argv[2]` serait le chemin complet trouvé par `execlp` dans le `PATH` (`/home/sar/bin/testinterp`).

**8.6** Programme `ex8_6`.

**8.7** `opendir` pose `FD_CLOEXEC`, `open` non. Programme `ex8_7`.
