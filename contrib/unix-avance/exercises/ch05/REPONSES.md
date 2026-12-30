# Chapitre 5

**5.1** Programme `ex5_1`.

**5.2** Avec un tampon de 4, `fgets` rend au plus 3 caractères par appel ; une ligne longue est copiée en plusieurs morceaux et la sortie reste identique. Programme `ex5_2`.

**5.3** `printf` a réussi et n'a écrit aucun caractère (chaîne vide). Une erreur donne une valeur négative.

**5.4** `getchar` rend un `int`. Rangé dans un `char`, `EOF` se confond avec l'octet 255 si `char` est signé, ou n'est jamais reconnu (boucle infinie) si `char` est non signé. Il faut déclarer `int c`.

**5.5** `fflush(fp)` puis `fsync(fileno(fp))`. Programme `ex5_5`.

**5.6** La bibliothèque vide la sortie tamponnée par ligne quand on lit sur l'entrée interactive (`fgets`). Ce n'est pas garanti par ISO C : un `fflush` explicite est plus sûr.

**5.7** `funopen` est propre à BSD ; `ex5_7` fait la même chose sous Linux avec `fopencookie`. La version FreeBSD/macOS n'est pas écrite ni testée.
