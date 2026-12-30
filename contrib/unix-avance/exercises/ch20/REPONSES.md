# Chapitre 20

Les réponses portent sur la bibliothèque de `db/`, organisée autrement que celle du livre.

**20.1** La question vise `_db_dodelete` : reporter le verrou de la liste libre après l'écriture des données est possible, mais il faut le tenir avant de lire la tête de liste, sinon deux suppressions peuvent y accrocher deux enregistrements et en perdre un. Dans `db.c`, `release` le prend pour toute la modification.

**20.2** Sans verrou, `db_nextrec` peut lire la clé avant la suppression, puis les données après qu'elles ont été effacées ou réutilisées : bonne clé, mauvaises données.

**20.3** Avec un verrouillage obligatoire, les verrous pris pour écrire bloqueraient aussi les lecteurs ordinaires (`read`) des zones verrouillées. Linux n'a plus de verrouillage obligatoire.

**20.4** `db_setsync(db, 1)` : `fdatasync` des données puis de l'index avant le retour de `db_store` et `db_delete`. Cela ne rend pas les mises à jour atomiques en cas de panne.

**20.5** L'index pointerait un moment vers des données absentes ; après une panne, l'enregistrement serait illisible. Données d'abord.

**20.6** Programme `ex20_6`. La fonction de hachage répartit mal les clés très semblables ; comparer la chaîne la plus longue à la moyenne.

**20.7** `db_create(chemin, nhash, mode)` ; le nombre de chaînes est écrit dans l'en-tête de l'index.

**20.8** **Non testé** : pas de NFS disponible. Les verrous `fcntl` sur NFS dépendent du serveur et du démon de verrouillage, et chaque opération fait des allers-retours réseau.

**20.9** Déjà le cas : chaque enregistrement garde ses capacités (`keycap`, `datcap`) et un enregistrement libre assez grand est réutilisé.

**20.10** `ex20_10 ancien nouveau nhash` ; l'option `-1` lit le premier format de ce projet (avant 20.7). Les bases créées avant ce changement ne s'ouvrent plus sans conversion.
