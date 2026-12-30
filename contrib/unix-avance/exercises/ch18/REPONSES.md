# Chapitre 18

**18.1** Programme `ex18_1`, puis taper `reset` suivi de Ctrl-J.

**18.2** Avec la parité « collante » : `PARENB | CMSPAR`, où `PARODD` met le bit à 1 et son absence à 0 (`CMSPAR` est une extension).

**18.3** `vi` lit en mode non canonique avec en général `MIN = 1`, `TIME = 0` ; on le voit avec `stty -a < /dev/pts/N`. **Non vérifié** ici avec un `vi` en cours d'exécution.
