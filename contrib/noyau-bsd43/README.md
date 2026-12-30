# Mécanismes de 4.3BSD et 4.4BSD, réécrits pour apprendre

Notre propre code, écrit à partir de zéro d'après les principes généraux des systèmes 4.3BSD et 4.4BSD. Ce n'est ni le code de Berkeley ni un extrait de livre, et ce n'est pas compatible avec eux. Les mécanismes tournent comme des programmes ordinaires (pas dans un noyau).

| Mécanisme | Fichiers | Ce qu'il montre |
|---|---|---|
| Ordonnanceur | `src/ordonnanceur.*` | 32 files, priorité selon le temps consommé et `nice`, oubli selon la charge, sommeil et réveil |
| Pagination | `src/pagination.*` | pages à la demande, horloge à deux aiguilles, échange |
| Cache de tampons | `src/cache.*` | hachage, moins récemment utilisé, écriture différée |
| Système de fichiers | `src/ffs.*` | groupes de cylindres, fragments, bloc indirect, placement des répertoires et fichiers |
| Tube | `src/mbuf.*` | chaînes de mbufs, seuil haut |
| Terminal | `src/terminal.*` | modes canonique, cbreak, brut ; effacement, signaux, ^S/^Q |
| Allocateur du noyau | `src/allocateur.*` | puissances de deux, `free` sans la taille |
| Processus | `src/processus.*` | fork, exec, exit, wait, signaux, groupes, sessions, lecture du terminal en tâche de fond |
| Descripteurs et vnodes | `src/vnode.*` | `dup2`, trous, `readv`/`writev`, périphérique, fichiers en mémoire, montage |
| Journal | `src/lfs.*` | écriture jamais sur place, nettoyeur de segments |
| Sockets locales | `src/prise.*` | flux et datagrammes, `listen`/`accept`, passage de descripteur |
| Routage | `src/route.*` | préfixe le plus long |
| mmap | `src/memoire.*` | projection partagée ou privée, copie à l'écriture |

Lancer les essais (avec contrôle de la mémoire) :

```
make
```

## Limites

- Système de fichiers : format à nous ; réécrire un fichier n'est pas atomique, donc un disque plein pendant la mise à jour d'un répertoire perd son contenu. Ni droits, ni liens, ni chemins, ni réparation.
- Les mécanismes sont indépendants : la copie à l'écriture (`memoire`) n'est pas reliée à la pagination.
- Sockets du domaine local seulement ; les identifiants passés sont de simples nombres.
- Pas faits : protocoles TCP/IP, système de fichiers réseau (NFS), pilotes, démarrage du système.

Thèmes suivis d'après la vue d'ensemble de 4.4BSD (chapitre 2 de *The Design and Implementation of the 4.4BSD Operating System*, McKusick et al.). Le texte du chapitre n'est pas copié ici.
