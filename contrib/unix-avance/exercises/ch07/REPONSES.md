# Chapitre 7

**7.1** `printf` rend le nombre de caractères écrits (13), resté dans le registre de retour. Cela valait avant C99 ; depuis, sortir de `main` sans `return` rend 0.

**7.2** À la terminaison si la sortie n'est pas un terminal (tampon plein), sinon à chaque retour à la ligne.

**7.3** Pas de moyen portable. Sous Linux : `/proc/self/cmdline` (programme `ex7_3`).

**7.4** Pour qu'un pointeur nul déréférencé provoque une faute au lieu de lire des données.

**7.5** Programme `ex7_5`.

**7.6** `calloc` met tous les bits à 0 : des `long` valent 0. Pour des pointeurs, C ne garantit pas que le pointeur nul soit « tous les bits à 0 » (c'est vrai sur les machines usuelles).

**7.7** Le tas et la pile n'existent qu'à l'exécution ; `size` lit le fichier.

**7.8** Le fichier contient aussi l'en-tête, la table des symboles, les informations de débogage, les relocalisations.

**7.9** Avec les bibliothèques partagées, le code de `printf` n'est pas copié dans l'exécutable.

**7.10** Non. `val` interne n'existe plus à la sortie de son bloc ; `*ptr` après le `}` est indéfini (l'emplacement peut être réutilisé).
