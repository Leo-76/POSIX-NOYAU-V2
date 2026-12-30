# Chapitre 1

**1.1** `ls -ldi /etc/. /etc/..` montre deux numéros d'i-node différents ; `ls -ldi /. /..` montre deux fois le même : la racine est son propre parent.

**1.2** Les identifiants manquants ont été donnés à d'autres processus créés entre les deux exécutions : le système est multitâche.

**1.3** `perror` reçoit un pointeur : `const` promet qu'elle ne modifie pas la chaîne visée. `strerror` reçoit un entier par valeur, qu'elle ne peut pas modifier chez l'appelant ; `const` n'apporterait rien.

**1.4** En 2038 (19 janvier, 03:14:07 UTC). On repousse la limite avec un `time_t` de 64 bits (ou non signé : 2106). Cela change l'ABI : il faut recompiler, et les formats de fichiers et protocoles qui stockent 32 bits restent limités.

**1.5** 2^31 / 100 / 86400 ≈ 248 jours.
