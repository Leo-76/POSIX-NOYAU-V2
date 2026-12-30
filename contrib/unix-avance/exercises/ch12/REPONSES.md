# Chapitre 12

**12.1** Vers un fichier, la sortie est tamponnée par blocs : ce qui est dans le tampon au moment du `fork` est dupliqué et apparaît deux fois. (`ch12/atfork.c` fait `fflush` avant `fork`, mais les messages écrits par les gestionnaires après restent tamponnés.)

**12.2** Programme `ex12_2`.

**12.3** Bloquer les signaux empêche la réentrée par un gestionnaire, mais `malloc`, `pthread_once` et le mutex ne sont pas sûrs dans un gestionnaire, et le masque n'est posé qu'une fois la fonction entrée. Ce n'est pas suffisant pour la déclarer async-signal-safe.

**12.4** Sous FreeBSD, la bibliothèque appelle elle-même `getenv` pendant l'initialisation de `malloc` ou des threads : remplacer `getenv` par une version qui alloue peut boucler. **Non vérifié** : aucun FreeBSD n'a été utilisé.

**12.5** Pour exécuter un autre programme, isoler les pannes et la mémoire, changer d'identité, ou devenir un démon.

**12.6** `select` avec délai, qui ne touche ni à `SIGALRM` ni à l'alarme partagée : programme `ex12_6`.

**12.7** Non de façon sûre : la détruire alors que des threads du parent attendaient dessus est indéfini dans l'enfant, où ces threads n'existent pas. POSIX ne fournit pas de remise à zéro fiable ; l'enfant devrait se limiter aux fonctions async-signal-safe puis faire `exec`.

**12.8** `clock_nanosleep(CLOCK_REALTIME, TIMER_ABSTIME, …)` attend directement l'heure voulue : inutile de calculer la durée relative.
