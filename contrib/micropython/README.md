# MicroPython 1.29.0

Les fichiers de [MicroPython](https://github.com/micropython/micropython) (version 1.29.0) dont la commande
`python` a besoin, sous licence MIT (voir LICENSE). Ce code n'a pas été récrit : il est repris tel quel.
Seul `shared/libc/printf.c` est retiré, la bibliothèque du dépôt ayant le sien.

- `py/`, `extmod/`, `shared/`, `lib/` : les sources ; `sources.txt` liste celles qui sont compilées.
- `genhdr/` : les en-têtes générés par la construction de MicroPython (noms internes, modules), pour la
  configuration de `usr.bin/python/mpconfigport.h`. Changer cette configuration peut demander de les
  régénérer avec la construction d'origine.

La partie propre à POSIX-NOYAU est dans `usr.bin/python/`. Pas de `pip` ni la bibliothèque standard de
CPython.
