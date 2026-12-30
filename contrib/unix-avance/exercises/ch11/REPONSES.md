# Chapitre 11

**11.1** La mémoire doit survivre au thread : allouée par l'appelant (`ex11_1`) ou par `malloc` (`ch11/badexit.c`).

**11.2** Il faut tenir le verrou en écriture pour changer l'identifiant du travail ; `job_remove` doit vérifier l'appartenance sous ce même verrou, sinon le travail peut changer de propriétaire entre la recherche et le retrait.

**11.3** Une variable de condition s'utilise avec un mutex, pas avec un verrou lecteurs-écrivain ; `signal` peut réveiller le mauvais thread (il faut `broadcast` ou une condition par thread) ; il faut prévoir l'arrêt. Programme `ex11_3`.

**11.4** Les deux sont correctes. Signaler après avoir déverrouillé évite qu'un thread réveillé se bloque aussitôt sur le mutex ; signaler avant donne un ordonnancement plus prévisible. La condition doit être modifiée sous le mutex dans les deux cas.

**11.5** Un mutex, une variable de condition, un compteur et un numéro de tour. Programme `ex11_5`.
