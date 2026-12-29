# xnu/ : appels à la manière de Mach et de XNU

Réécriture, fichier par fichier, de `sys/xnu/` pour le noyau d'essai. Aucun code d'Apple n'est repris ;
rien n'est compatible binaire avec XNU.

| Fichier | Contenu | Écart avec `sys/xnu/` |
|---|---|---|
| `aiguillage.c` | aiguillage des appels | nouveau (V1 le fait dans son aiguillage général) |
| `osfmk/kern/host.c` | host_info | calcule aussi la charge moyenne (`sys/gnu/kern/mach_factor.c` dans V1) |
| `osfmk/kern/clock.c` | horloges | calendrier lu dans la puce CMOS au démarrage |
| `osfmk/kern/sync_sema.c` | sémaphores | entre processus ; pas de droits |
| `osfmk/kern/task.c` | task_info, régions | un fil par processus : la liste des fils et thread_info ne sont pas repris |
| `osfmk/vm/vm_region.c` | régions d'un processus | |
| `osfmk/ipc/` | ports, messages, inventaire | pas d'utilisateurs : tout processus peut envoyer |
| `bsd/kern/kern_mib.c` | noms du MIB | le noyau n'a pas de sysctl : ces noms seulement |

Les programmes d'essai sont dans `user/compat.c` (commande `compat` au shell).
